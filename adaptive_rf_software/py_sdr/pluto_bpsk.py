#!/usr/bin/env python3

import argparse
import time
import numpy as np
from scipy.signal import correlate

MAX_PAYLOAD = 255

# Barker codes, aperiodic autocorrelation sidelobes of magnitude <= 1
BARKER13 = np.array([1, 1, 1, 1, 1, -1, -1, 1, 1, -1, 1, -1, 1])
BARKER5 = np.array([1, 1, 1, -1, 1])
PREAMBLES = {
    "barker13": BARKER13,                    # 13 symbols, sidelobes 1/13 (~7.7 %), ~11 dB gain
    "barker65": np.kron(BARKER13, BARKER5),  # 65 symbols, sidelobes 13/65 (20 %), ~18 dB gain, 
                                             # kronecker product ie each component of A gets multiplied by B
}


def set_preamble(name):
    global NPRE, PRE_SYM, PREAMBLE_BITS
    PRE_SYM = PREAMBLES[name].astype(float) # select from barkers
    PREAMBLE_BITS = (PRE_SYM > 0).astype(np.uint8) # take from array and set -1 1 to 0 1
    NPRE = len(PRE_SYM) # length in preamble


set_preamble("barker13")


def rrc(beta, span, sps):
    """Root-raised-cosine filter, unit energy, length span*sps+1 (odd)."""
    t = np.arange(-span * sps // 2, span * sps // 2 + 1) / sps
    h = np.zeros_like(t)
    for i, ti in enumerate(t):
        if abs(ti) < 1e-12:
            h[i] = 1.0 - beta + 4 * beta / np.pi
        elif abs(abs(ti) - 1 / (4 * beta)) < 1e-9:
            h[i] = (beta / np.sqrt(2)) * (
                (1 + 2 / np.pi) * np.sin(np.pi / (4 * beta))
                + (1 - 2 / np.pi) * np.cos(np.pi / (4 * beta)))
        else:
            h[i] = (np.sin(np.pi * ti * (1 - beta))
                    + 4 * beta * ti * np.cos(np.pi * ti * (1 + beta))) / (
                np.pi * ti * (1 - (4 * beta * ti) ** 2))
    return h / np.sqrt(np.sum(h ** 2))


def crc16(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def shape(symbols, h, sps):
    up = np.zeros(len(symbols) * sps)
    up[::sps] = symbols
    return np.convolve(up, h)

# TX
def build_tx(payload: bytes, h, sps, gap_syms=96):
    assert len(payload) <= MAX_PAYLOAD
    body = bytes([len(payload)]) + payload
    body += crc16(body).to_bytes(2, "big")
    bits = np.concatenate([PREAMBLE_BITS, np.unpackbits(np.frombuffer(body, np.uint8))])
    wave = shape(2.0 * bits - 1.0, h, sps)
    wave = np.concatenate([wave, np.zeros(gap_syms * sps)])
    if len(wave) < 4096:
        wave = np.concatenate([wave, np.zeros(4096 - len(wave))])
    wave = wave / np.max(np.abs(wave)) * 0.9
    return (wave + 0j) * 2 ** 14          # Pluto DAC is 12-bit, libiio expects ±2^14 scale

# RX
def costas(s, pre_sym, alpha=0.08, beta=0.004):
    """Decision-directed 2nd-order Costas loop. First NPRE symbols are known."""
    c = np.sum(s[:NPRE] * pre_sym)
    amp = abs(c) / NPRE
    phase = np.angle(c)
    freq = 0.0
    out = np.empty(len(s), dtype=complex)
    for k, x in enumerate(s):
        y = x * np.exp(-1j * phase) / amp
        out[k] = y
        d = pre_sym[k] if k < NPRE else (1.0 if y.real >= 0 else -1.0)
        err = d * y.imag
        freq += beta * err
        phase += freq + alpha * err
    return out


def decode(rx, fs, h, sps, max_cfo=50e3):
    """Return list of (payload, info) for every CRC-valid frame in the buffer."""
    x = rx - np.mean(rx)
    n = np.arange(len(x))

    # --- coarse CFO: BPSK^2 -> tone at 2*df
    nfft = 4 * len(x)
    X = np.abs(np.fft.fft(x ** 2, nfft))
    f = np.fft.fftfreq(nfft, 1 / fs)
    X[np.abs(f) > 2 * max_cfo] = 0
    cfo = f[np.argmax(X)] / 2
    x = x * np.exp(-2j * np.pi * cfo * n / fs)

    # --- frame detection: normalised correlation with preamble waveform
    pre_wave = shape(PRE_SYM, h, sps)
    corr = np.abs(correlate(x, pre_wave, mode="valid", method="fft"))
    e = np.concatenate([[0], np.cumsum(np.abs(x) ** 2)])
    win = len(pre_wave)
    local = np.sqrt(np.maximum(e[win:] - e[:-win], 1e-12))[:len(corr)]
    metric = corr / (local * np.linalg.norm(pre_wave))
    cand = np.flatnonzero(metric > 0.5)
    cand = cand[np.argsort(-metric[cand])]

    chosen = []
    for p in cand:
        if all(abs(p - q) > win for q in chosen):
            chosen.append(p)

    # --- demod each candidate
    D = (len(h) - 1) // 2
    mf = np.convolve(x, h)
    results = []
    for p in sorted(chosen):
        start = p + 2 * D
        nsym = min(NPRE + 8 * (1 + MAX_PAYLOAD + 2), (len(mf) - start - 1) // sps + 1)
        if nsym < NPRE + 24:
            continue
        s = mf[start + sps * np.arange(nsym)]
        y = costas(s, PRE_SYM)
        bits = (y.real >= 0).astype(np.uint8)[NPRE:]
        length = int(np.packbits(bits[:8])[0])
        need = 8 * (1 + length + 2)
        if len(bits) < need:
            continue
        body = np.packbits(bits[:need]).tobytes()
        if crc16(body[:-2]) != int.from_bytes(body[-2:], "big"):
            continue
        # error-vector magnitude / SNR estimate over the frame
        ys = y[:NPRE + need].real
        snr = 10 * np.log10(1 / max(np.mean((np.abs(ys) - 1) ** 2), 1e-9))
        results.append((body[1:-2], dict(pos=int(p), cfo=cfo, metric=float(metric[p]), snr=snr)))
    return results


def main():
    ap = argparse.ArgumentParser(description="PlutoSDR BPSK transceiver (libiio)")
    ap.add_argument("mode", choices=["tx", "rx", "trx"])
    ap.add_argument("--uri", default="ip:192.168.2.1", help="e.g. ip:192.168.2.1 or usb:1.2.5")
    ap.add_argument("--fc", type=float, default=2.45e9, help="carrier [Hz]")
    ap.add_argument("--fs", type=float, default=1e6, help="sample rate [Hz]")
    ap.add_argument("--sps", type=int, default=8, help="samples per symbol")
    ap.add_argument("--tx-gain", type=float, default=-40, help="TX attenuation, 0 to -89 dB")
    ap.add_argument("--rx-gain", type=float, default=30, help="RX manual gain [dB]")
    ap.add_argument("--preamble", choices=list(PREAMBLES), default="barker13",
                    help="sync word; must match on TX and RX")
    ap.add_argument("--msg", default="Hello from PlutoSDR BPSK!")
    ap.add_argument("--rx-size", type=int, default=2 ** 17, help="RX buffer samples")
    ap.add_argument("--iters", type=int, default=0, help="RX iterations (0 = forever)")
    a = ap.parse_args()

    import adi

    set_preamble(a.preamble)
    h = rrc(0.35, 10, a.sps)
    sdr = adi.Pluto(uri=a.uri)
    sdr.sample_rate = int(a.fs)

    if a.mode in ("tx", "trx"):
        sdr.tx_lo = int(a.fc)
        sdr.tx_rf_bandwidth = int(a.fs)
        sdr.tx_hardwaregain_chan0 = a.tx_gain
        sdr.tx_cyclic_buffer = True
        tx = build_tx(a.msg.encode(), h, a.sps)
        sdr.tx_destroy_buffer()
        sdr.tx(tx)
        print(f"TX: {len(a.msg)} bytes, {len(tx)} samples/period, cyclic")
        if a.mode == "tx":
            try:
                while True:
                    time.sleep(1)
            except KeyboardInterrupt:
                sdr.tx_destroy_buffer()
                return

    sdr.rx_lo = int(a.fc)
    sdr.rx_rf_bandwidth = int(a.fs)
    sdr.gain_control_mode_chan0 = "manual"
    sdr.rx_hardwaregain_chan0 = a.rx_gain
    sdr.rx_buffer_size = a.rx_size
    for _ in range(3):          # flush stale buffers after (re)configuration
        sdr.rx()

    i = 0
    try:
        while a.iters == 0 or i < a.iters:
            rx = np.asarray(sdr.rx(), dtype=complex)
            res = decode(rx, a.fs, h, a.sps)
            if res:
                for payload, info in res:
                    print(f"RX OK  {payload!r}  cfo={info['cfo']:+.0f} Hz  "
                          f"corr={info['metric']:.2f}  SNR~{info['snr']:.1f} dB")
            else:
                print(f"no valid frame (rms={np.sqrt(np.mean(np.abs(rx)**2)):.0f})")
            i += 1
    except KeyboardInterrupt:
        pass
    finally:
        if a.mode == "trx":
            sdr.tx_destroy_buffer()


if __name__ == "__main__":
    main()
