# Hardware (PCB & Mechanical CAD)

Final electronic and mechanical design files for the **Team Syntropy TRL-4 Electrocoagulation Water Purifier**.

## PCB (`pcb/altium/`)

Created in **Altium Designer** (final submission revision):

- `EDP_PCBversion.SchDoc` — Complete schematic diagram (ATmega328P, 5 V regulation, crystal, pull-ups, headers for INA219, BTS7960, relay module, XKC sensors, float switches, I2C LCD/expander, and optional pH sensor provisions).
- `PCB1.PcbDoc` — Final PCB layout corresponding to the assembled board pictured in [`../media/pcb_assembled.jpeg`](../media/pcb_assembled.jpeg) and rendered in [`../media/pcb_3d_cad.png`](../media/pcb_3d_cad.png).

## Mechanical CAD (`cad/`)

Created in **SolidWorks** (`.SLDPRT` parts and `.SLDASM` assemblies):

### `cad/control_enclosure/`
Top-mounted 3D-printed electronics enclosure housing the custom PCB, relay board, motor driver, current sensor, and 16×2 I2C LCD:
- `pcbensimulation.SLDASM` — Top-level control unit assembly
- `pcb enclosure.SLDPRT`, `pcbcover.SLDPRT` — Custom 3D-printed enclosure body & lid
- `STEP_[No Variations] for PCB1.PcbDoc.SLDASM` — Exported PCB 3D model
- `1602A_I2C_LCD Module.SLDPRT`, `4 Channel Relay Board.SLDPRT`, `BTS7960.SLDPRT`, `CJMCU-219 INA219 (1).step.SLDPRT` — Off-the-shelf module models

### `cad/reactor/`
- `reac ass.SLDASM` — EC reactor assembly
- `stabilizer.SLDPRT` — Electrode stabilizer part

### `cad/custom_ball_valve/`
- `valve-assembly.SLDASM`, `valve -ball valve.SLDPRT`, `valve -pipe part.SLDPRT` — Custom ball valve design (V2)
