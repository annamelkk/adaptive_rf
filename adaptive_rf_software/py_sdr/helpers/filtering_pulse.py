import numpy as np
import matplotlib.pyplot as plt
from scipy import signal

num_symbols = 10
sps = 8

bits = np.random.randint(0, 2, num_symbols) # 0s or 1s

# generated bits
for bit in bits:
    print(bit)

# plot impulses -1 1
x = np.array([])
for bit in bits:
    pulse = np.zeros(sps) # 1D array with length sps
    pulse[0] = bit*2 - 1 # set first val to -1 or 1
    x = np.concatenate((x, pulse))

plt.figure(0)
plt.plot(x, '.-')
plt.grid(True)
plt.show()

# raised-cosine filter
num_taps = 101 # time vector
beta = 0.35
Ts = sps # sample rate is 1 Hz, so sample period is 1, so *symbol* period is 8
t = np.arange(num_taps) - (num_taps-1)//2
h = np.sinc(t/Ts) * np.cos(np.pi*beta*t/Ts) / (1 - (2*beta*t/Ts)**2)
plt.figure(1)
plt.plot(t, h, '.')
plt.grid(True)
plt.show()

# filter signal, in order to apply the pulse shaping
x_shaped = np.convolve(x, h)
plt.figure(2)
plt.plot(x_shaped, '.-')
for i in range(num_symbols):
    plt.plot([i*sps+num_taps//2,i*sps+num_taps//2], [0, x_shaped[i*sps+num_taps//2]])
plt.grid(True)
plt.show()
