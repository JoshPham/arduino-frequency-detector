
# Arduino-Based Piezoelectric Frequency Detection System

The project consisted of building an Arduino-based embedded system to detect vibrations produced by mechanical tuning forks through a piezoelectric sensor module and identify specific frequencies from four predefined target frequencies. Using the Goertzel algorithm, the system identifies the dominant target frequency and illuminates the corresponding LED.

Initially, I began researching projects combining hardware components like the piezo sensor module and microcontroller, while focusing on signal processing rather than simply controlling an output component. In addition, I wanted to discover the relationship between mechanical, electrical, and computer engineering and develop my knowledge of DSP applications on microcontrollers.

<p align="center">
  <img src="images/prototype.jpg" alt="Complete frequency detector prototype with tuning forks" width="420">
</p>

## Project Demonstration

[Watch the project demonstration](images/demo.mp4)

| 128 Hz | 136.1 Hz | 256 Hz | 384 Hz |
| :---: | :---: | :---: | :---: |
| <img src="images/128Hz.jpg" width="180" alt="128 Hz demonstration"> | <img src="images/136.1Hz.jpg" width="180" alt="136.1 Hz demonstration"> | <img src="images/256Hz.jpg" width="180" alt="256 Hz demonstration"> | <img src="images/384Hz.jpg" width="180" alt="384 Hz demonstration"> |
| Green LED | Red LED | Blue LED | Yellow LED |

## Hardware

| Component | Quantity | Purpose |
| --- | ---: | --- |
| ELEGOO Uno R3 (ATmega328P) | 1 | Signal acquisition and processing |
| MakerHawk analog piezo vibration sensor module | 1 | Piezoelectric sensor interface |
| Piezoelectric disc | 1 | Converts mechanical vibrations into electrical signals |
| 220 Ω resistors | 4 | LED current limiting |
| Green, red, blue, and yellow LEDs | 4 | Frequency indicators |
| Breadboard | 1 | Circuit prototyping |
| Jumper wires | As needed | Electrical connections |
| Tuning forks | 4 | Reference vibration sources |
| USB cable | 1 | Power and serial communication |

### Circuit Schematic

![KiCad circuit schematic](docs/Arduino%20Frequency%20Detection%20System.svg)

[Full schematic PDF](docs/Arduino%20Frequency%20Detection%20System.pdf) · [Editable KiCad files](hardware/)

The circuit ran off the 5 V power supplied by the USB cable connected to my laptop. I documented my breadboard in KiCad 10, adding the necessary connections between the components as well as a custom five-pin piezo sensor module symbol, which included connections to the external piezoelectric disc.

### Pin Mapping

| Arduino Pin | Connection | Function |
| --- | --- | --- |
| A0 | Sensor signal | Analog vibration input |
| 5V | Sensor VCC | Power supply |
| GND | Sensor and LED grounds | Common ground |
| D2 | Green LED through 220 Ω resistor | 128 Hz |
| D3 | Red LED through 220 Ω resistor | 136.1 Hz |
| D4 | Blue LED through 220 Ω resistor | 256 Hz |
| D5 | Yellow LED through 220 Ω resistor | 384 Hz |

## How It Works

```mermaid
flowchart LR
    A[Tuning fork] --> B[Piezo disc]
    B --> C[Sensor module]
    C --> D[Arduino ADC]
    D --> E[Goertzel algorithm]
    E --> F[Detection filters]
    F --> G[LED indicator]
```

After a vibrating tuning fork makes physical contact with the piezoelectric disc, the mechanical vibrations produce a changing voltage. This voltage passes through the sensor module and is captured as an analog signal by the Arduino microcontroller to identify the dominant target frequency.

### Digital Signal Processing (DSP)

To perform efficient calculations, the firmware utilized the Goertzel algorithm on the microcontroller to compute the spectral power at each of the four predefined target frequencies instead of computing the full frequency spectrum. This proved to be beneficial since a limited number of target frequencies were known beforehand.

The firmware performed each step in sequence:

1. Sampling 400 analog points at a nominal rate of 2 kHz.
2. Determining the average sample value and subtracting it to remove the estimated DC bias.
3. Finding the peak-to-peak signal strength.
4. Calculating spectral power at each target frequency using the Goertzel algorithm.
5. Comparing the strongest and second-strongest frequency power estimates.
6. Performing detection verification after the same frequency meets the threshold requirements in three consecutive sampling windows.
7. Activating the corresponding LED for approximately one second after the most recent confirmed detection.

### Firmware Parameters

| Parameter | Value |
| --- | --- |
| Nominal sampling rate | 2,000 Hz |
| Samples per window | 400 |
| Nominal sampling window | 200 ms |
| Minimum peak-to-peak signal strength | 60 ADC counts |
| Minimum strongest-to-second-strongest power ratio | 1.8 |
| Consecutive valid detections required | 3 |
| LED linger time | 1,000 ms |
| Serial baud rate | 9,600 |

Note that the sampling rate was programmatically set as a target rate and was not independently measured. Additional processing tasks and serial communication introduce delays between sampling windows.

## Development and Troubleshooting

### Single-LED Circuit Prototype

<p align="center">
  <img src="images/single_led_prototype.jpg" alt="Early single LED breadboard circuit" width="240">
  <img src="images/led_setup.jpg" alt="Four LED breadboard circuit" width="240">
</p>

Before progressing with multiple LEDs, I started by implementing a circuit containing a single LED indicator for simplicity. This allowed me to break down each step of the circuit to better understand the hardware setup as well as its functionality in relation to frequency detection.

### Preventing False Triggers

Stronger vibration intensity does not necessarily imply that the intended target frequency is present. For instance, a tap on the piezo disc may produce a high-amplitude signal without any clearly identifiable target frequency. As a result, I aimed to implement detection based on sustained mechanical vibrations.

Hence, the firmware considers three main criteria before declaring a detection:

- **Minimum amplitude threshold:** The peak-to-peak signal strength must reach the specified threshold.
- **Minimum frequency distinction:** The strongest frequency power estimate must be at least 1.8 times the second strongest.
- **Detection consistency:** The same frequency must meet both requirements in three consecutive sampling windows.

Furthermore, the LED stays lit for approximately one second after the most recent confirmed detection to make observation of the outcome clearer once the vibration dissipates.

Heuristically determined thresholds were used to balance sensitivity and reliability, and no formal calibration procedures were conducted. Although these results seemed fairly satisfactory, the current implementation is intended for demonstration purposes.

### KiCad ERC Ground Net Problem

When drawing out the circuit diagram in KiCad, I received an unexpected Electrical Rules Checker (ERC) error stating that a power input pin was not driven by a power output pin. Since there already existed a proper ground path through the Arduino, I could not understand why this problem persisted.

The issue was that I misunderstood how KiCad interprets power nets during electrical rule checking. Although the ground connections were present, KiCad did not recognize the ground net as being driven by a power source.

I needed to add a `PWR_FLAG` symbol to the ground net to indicate that it was externally supplied. After resolving this issue, no further errors occurred when re-running the ERC.

This helped me understand the difference between physical electrical connections and how KiCad interprets power connections when validating a schematic.

### Final ERC Results

After running the ERC checks in KiCad with the enabled settings, my design resulted in zero detected errors and zero warnings.

| ERC Result | Count |
| --- | ---: |
| Errors | 0 |
| Warnings | 0 |

## Testing and Results

The prototype successfully identified the four target frequencies using their corresponding tuning forks. I activated each tuning fork, brought it into contact with the piezo disc, and noted whether the correct LED illuminated.

| Nominal Tuning Fork Frequency | Expected Output | Observed Output |
| --- | --- | --- |
| 128 Hz | Green LED | Match |
| 136.1 Hz | Red LED | Match |
| 256 Hz | Blue LED | Match |
| 384 Hz | Yellow LED | Match |

<p align="center">
  <img src="images/circuit_top_view.jpg" alt="Top view of the breadboard prototype" width="260">
  <img src="images/circuit_wiring.jpg" alt="Arduino and piezo sensor wiring" width="260">
</p>

Since these tests were qualitative functional demonstrations, no systematic testing procedure was conducted. Classification accuracy, false-positive rates, and independent frequency calibration were not measured.

## Setup and Usage

1. Assemble the circuit based on the KiCad schematic.
2. Open [`frequency_detector.ino`](firmware/frequency_detector/frequency_detector.ino) in the Arduino IDE.
3. Select the Arduino Uno board and the appropriate USB port.
4. Compile and upload the sketch.
5. Open the Serial Monitor at 9,600 baud to view signal strength, spectral power estimates, power ratios, and frequency detection information.
6. Activate a tuning fork and press its stem against the piezoelectric disc.
7. Observe the corresponding LED.

No additional libraries are required beyond the Arduino core.

## Repository Structure

```text
arduino-frequency-detector/
├── firmware/
│   └── frequency_detector/
│       └── frequency_detector.ino
├── hardware/       # KiCad project and custom symbol library
├── docs/           # PDF and SVG schematic exports
├── images/         # Prototype photos and demonstration video
├── .gitignore
├── LICENSE
└── README.md
```

## Limitations and Future Improvements

- Measure the actual sampling frequency.
- Implement more accurate sampling intervals using hardware timers.
- Repeat testing with multiple trial runs to collect statistical data on detection accuracy and false-positive rates.
- Experiment with window functions to reduce spectral leakage, especially between the closely spaced target frequencies of 128 Hz and 136.1 Hz.
- Analyze the analog signal with an oscilloscope.
- Improve the mechanical mounting of the piezoelectric disc for more consistent vibration measurements.
- Design and fabricate a PCB to replace the breadboard wiring.

The current implementation is a working breadboard prototype intended for demonstration and educational purposes. It is not a calibrated general-purpose frequency measurement instrument.

## Author

Josh Pham

## License

This project is licensed under the [MIT License](LICENSE).
