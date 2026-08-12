# Schematic v1

## Features 
- uses a Si5351 breakout board as the clock source
- 7400 IC to convert logic levels and as a small amplifier to maintain the clock signal
- Butterworth filter for 20 m (based on trUSDX design)
- SMD GPS rated for high altitude
- FT43 ferite can be installed onthe PCB to make it a stand alone tracker

![](./blob/Schematic_v1.png)

## PCB

<img src="./blob/PCB.png" alt="Architecture" width="50%">

## Todo

- [ ] add a final amplifier to mach the impedance
	- SWR protection
- [ ] Make a smaller PCB
- [ ] Build day if there is interest