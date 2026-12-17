//usr/bin/gcc "$0" -o bin/convolve_fft -Wall -Wextra -O3 -lm && ./bin/convolve_fft "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/io/writer.h"

int main(void)
{
    // The keys stop after two seconds. Leave two more for the room to decay.
    func chord = add(piano_electric(D3), piano_electric(Fs4), piano_electric(A4));
    func keys = mul_(.3, smooth_(2, 1.9, chord));
    func tail = decay_(.35, lpf_(3200, white()));
    func room = add(impulse_create(), delay_(.03, mul_(.012, tail)));

    // Swap convolve_fft_seconds for convolve_seconds to compare the two renders.
    func music = convolve_fft_seconds(2, room, keys);
    return write_mono(4, "output/convolve_fft.wav", music);
}
