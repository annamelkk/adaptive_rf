import numpy as np
import matplotlib.pyplot as plt

H = np.hstack(( np.zeros(20), np.arange(10)/10, np.zeros(20) ))
w = np.linspace(-0.5, 0.5, 50)

# not symmetrical around 0 Hz, so filter with complex taps is needed
plt.plot(w, H, '.-')
plt.show()

# filter taps = filter coefficients
h = np.fft.ifftshift(np.fft.ifft(np.fft.ifftshift(H))) # first shift centers around f domain, second around t domain
plt.plot(np.real(h)) # in phase
plt.plot(np.imag(h)) # quadrature
plt.legend(['real','imag'], loc=1)
plt.show()

window = np.hamming(len(h)) # windowing fucntion for decay at endpoints
h = h * window

# take the taps found (IMPULSE RESPONSE) and do an FFT of taps
H_fft = np.fft.fftshift(np.abs(np.fft.fft(h, 1024)))
plt.plot(H_fft)
plt.show()

