#! /usr/bin/python3

"""
Student: David Tso
Lab 11
This script configures the radio by grabbing
user inputs from the webpage.
Some code generated with AI.
"""

import cgi, cgitb
import sys
import subprocess

# Radio register definitions
RADIO_BASE = 0x43c00000
ADC_PINC_ADDR = RADIO_BASE + 0x00
TUNER_PINC_ADDR = RADIO_BASE + 0x04
CONTROL_ADDR = RADIO_BASE + 0x08

# Used for radio control register
# Bit 0 = DDS reset, Bit 1 = output valid signal (Enable bit)
RESET_MASK = 1 << 0
ENABLE_MASK = 1 << 1

# Constants for calculating phase increment
DDS_PHASE_WIDTH = 27
CLOCK_FREQ = 125e6

# Calculate the radio ADC phase increment
def calculate_pinc(freq):
    pinc = freq * (2 ** DDS_PHASE_WIDTH) / CLOCK_FREQ
    return int(pinc)

# Calculate the radio tuning phase increment
def calculate_tuner_pinc(freq):
    pinc = -1.0 * freq * (2 ** DDS_PHASE_WIDTH) / CLOCK_FREQ
    return int(pinc) & 0xFFFFFFFF # Convert negative PINC to unsigned 32-bit representation for devmem

# Write a value to a register address using devmem
def write_register(address, value):
    subprocess.run(
        ["devmem", hex(address), "32", str(value)],
        check=True
    )

# Calculate both phase increments for ADC and tuner,
# then write them to the respective radio registers.
def configure_frequencies(adc_freq_hz, tune_freq_hz):
    adc_pinc = calculate_pinc(adc_freq_hz)
    tuner_pinc = calculate_tuner_pinc(tune_freq_hz)
    write_register(ADC_PINC_ADDR, adc_pinc)
    write_register(TUNER_PINC_ADDR, tuner_pinc)
    print("ADC input: %d Hz, ADC PINC: %d (0x%08X)<br>" %
        (adc_freq_hz, adc_pinc, adc_pinc))
    print("Tuner input: %d Hz, Tuner PINC: %d (0x%08X)<br>" %
        (tune_freq_hz, tuner_pinc, tuner_pinc))

# Enable or disable radio output
def set_streaming(enable):
    # Read current control register
    result = subprocess.run(
        ["devmem", hex(CONTROL_ADDR)],
        capture_output=True,
        text=True,
        check=True
    )

    control = int(result.stdout.strip(), 16)

    # Set or clear output enable bit
    if enable:
        control |= ENABLE_MASK
    else:
        control &= ~ENABLE_MASK

    # Write updated control register
    write_register(CONTROL_ADDR, control)

if __name__ == "__main__":
    # Create instance of FieldStorage
    form = cgi.FieldStorage()

    # Get data from fields
    adc_freq_hz  = int(form.getvalue('adc_freq_hz', 0))
    tune_freq_hz  = int(form.getvalue('tune_freq_hz', 0))
    streaming = form.getvalue('streaming')

    # Send the result to the browser
    print("Content-type:text/html")
    print()
    print("<html>")
    print("<head>")
    print("<title>Radio Configurator</title>")
    print("</head>")
    print("<body>")
    print("<h2>Radio Configurator</h2>")
    print("Setting up the radio now...<br>")

    # Initialize control register
    write_register(CONTROL_ADDR, 0)

    # Configure the ADC and Tuning frequencies of the radio
    configure_frequencies(adc_freq_hz, tune_freq_hz)
    print("<br>Configured radio frequencies!<br>")
    print("ADC Freq = %d Hz, Tune Freq = %d Hz<br>" %(adc_freq_hz,tune_freq_hz))

    # Set UDP streaming
    if (streaming == "streaming"):
        set_streaming(True)
        print("Streaming is Enabled<br>")
    else:
        set_streaming(False)
        print("Streaming is Disabled<br>")
    print("<br>All done!<br>")
    print('</body></html>')
