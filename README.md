# Electrocoagulation Water Purifier

**A cost-efficient, membrane-free household water purifier designed by Team Syntropy** for mitigating fluoride, hardness, and heavy-metal contamination linked to Chronic Kidney Disease of unknown etiology (CKDu) in Sri Lanka's Dry Zone.

Developed for **EN 1190: Engineering Design Project**, Department of Electronic and Telecommunication Engineering, **University of Moratuwa** (July 2026).

![Electrocoagulation Water Purifier Overview](media/pitch_overview.png)

---

## Why Electrocoagulation?

In Sri Lanka's Dry Zone, roughly **20% of wells** exceed the 1.0 mg/L fluoride standard and **50–64%** of groundwater sources exceed the 250 mg/L total hardness limit. Reverse Osmosis (RO) is commonly used, but it strips essential minerals, rejects **25–75%** of feed water, and requires expensive membrane replacements.

Our **TRL-4 proof-of-concept prototype** combines **automated electrocoagulation (EC)** with **activated carbon (CTO) post-filtration** to destabilize and bind contaminants while preserving essential minerals, targeting **~20% water rejection** and **0.5–0.8 Wh/L** energy consumption.

---

## Key Specifications

| Specification | Prototype Value (TRL-4) | Projected Scale-Up |
| :--- | :--- | :--- |
| **Purification rate** | 1 L/hour | 5–10 L/hour |
| **Energy consumption** | 0.5–0.8 Wh/L | — |
| **Standby power** | ~0.5 W | — |
| **Water rejection rate** | ~20% | — |
| **Storage capacity** | ~2 L | ~10 L |
| **Electrode lifespan** | 800 cycles (800 L) | ~1,600 cycles |
| **Carbon (CTO) filter lifespan** | 10,000 cycles (10,000 L) | — |
| **Main unit dimensions** | 500 (H) × 375 (W) × 265 (D) mm | — |
| **Control unit dimensions** | 65 (H) × 150 (W) × 180 (D) mm | — |
| **Weight** | ~12 kg (wall-mounted via French cleat) | — |
| **Supply voltage** | 12 V DC (fused, grounded ACP enclosure) | — |

---

## System Architecture

### Purification Pipeline

![Purifier Block Diagram](media/block_diagram.png)

1. **Single-Tank EC Reactor (4" PVC with conical sludge bottom)** — Holds 4 monopolar aluminum plates (5 mm gap). An inlet solenoid fills the reactor to the upper non-contact capacitive sensor (`XKC-Y25-V`).
2. **Faraday-Law Dosing & Polarity Reversal** — An `ATmega328P` integrates real-time electrode current from an `INA219` sensor to dose aluminum using Faraday's law while reversing polarity every 10 s via a `BTS7960` H-bridge to prevent electrode passivation.
3. **Settling & Coarse Extraction** — After a 45-minute settling phase, a diaphragm pump extracts clarified water from the middle zone through a horizontal perforated manifold wrapped in coarse mesh to avoid disturbing settled sludge.
4. **Activated Carbon (CTO) Polishing** — A 10-inch CTO filter removes color, taste, and odor before storing water in the ~2 L clean tank.
5. **Manual Sludge Blowdown** — Every 5 batches, the controller enters maintenance mode and prompts the user to open the bottom ball valve and acknowledge clearance.

### Electronic Control System

![Control System Block Diagram](media/control_block_diagram.png)

- **Microcontroller:** `ATmega328P` (Arduino UNO-compatible, 5 V logic, replaceable DIP)
- **Current sensing:** `INA219` (I2C) for Faraday dosing integration and 3.0 A overcurrent fault cutoff
- **Electrode driver:** `BTS7960` H-bridge (PWM + 10 s bipolarity reversal)
- **Actuation:** Opto-coupled relay module (inlet solenoid valve + diaphragm pump; 2 spare channels for a future motorized drain valve)
- **Level sensing:** 2× non-contact capacitive sensors (`XKC-Y25-V`) on the EC reactor + 2× float switches in the clean storage tank
- **User interface:** 16×2 I2C LCD and acknowledge push button via `PCF8574` expanders (PCB also includes unused provisions for a future inlet pH sensor)

---

## Prototype Gallery

| External View | Front Access (Reactor & Pump) | Rear Access (CTO & Storage) |
| :---: | :---: | :---: |
| ![Front View](media/prototype_front.jpeg) | ![Front Panel Removed](media/prototype_front_open.jpeg) | ![Rear Panel Removed](media/prototype_rear_open.jpeg) |

| Electrode Stack | Top-Mounted Control Unit | Assembled PCB & Relays |
| :---: | :---: | :---: |
| ![Aluminum Electrodes](media/electrodes.jpeg) | ![PCB Enclosure](media/pcb_enclosure_assembled.jpeg) | ![Assembled PCB](media/pcb_assembled.jpeg) |

| Control Schematic | PCB 3D CAD | Enclosure 3D CAD |
| :---: | :---: | :---: |
| ![PCB Schematic](media/pcb_schematic.png) | ![PCB 3D CAD](media/pcb_3d_cad.png) | ![PCB Enclosure CAD](media/pcb_enclosure_cad.png) |

<details>
<summary><strong>Design Evolution Sketches</strong></summary>

| Initial Concept | Revised Enclosure Sketch | Control Box Sketch |
| :---: | :---: | :---: |
| ![Initial Sketch](media/enclosure_sketch_initial.jpg) | ![Final Enclosure Sketch](media/enclosure_sketch_final.png) | ![PCB Enclosure Sketch](media/pcb_enclosure_sketch.png) |

</details>

---

## Testing & Results

![Water Sample Comparison](media/water_sample_comparison.jpeg)

- **Qualitative proof of concept (Bolgoda Lake water):** Confirmed full automated sequence (fill → current-integrated dosing with polarity reversal → settle → extract) with visible turbidity reduction and separated aluminum sludge (shown above: *input*, *treated output*, and *flushed sludge*).
- **Synthetic fluoride batch test (10 L):** At a programmed aluminum dose of **24 mg/L**, laboratory testing measured a fluoride reduction from **4.4 mg/L → 3.6 mg/L**. Because the initial fluoride concentration was unusually high (giving an Al:F mass ratio of ~5.4:1 vs. the 10:1–20:1 typically recommended), further dosage tuning, inlet pH control, cation-resin post-filtration, and reactor refinement are planned before claiming drinking-water compliance (SLS/WHO).

---

## Repository Structure

```text
electrocoagulation-water-purifier/
├── firmware/
│   ├── ec_purifier_controller/   # Main V6.2 single-tank SBR state machine (.ino)
│   ├── commissioning_priming/    # Pipe priming, leak check & CTO flush utility (.ino)
│   ├── hardware_diagnostics/     # Relay, BTS7960, sensor & LCD test sketch (.ino)
│   └── README.md
├── hardware/
│   ├── pcb/altium/               # Final Altium schematic & PCB layout (.SchDoc, .PcbDoc)
│   ├── cad/
│   │   ├── control_enclosure/    # Top-mounted 3D-printed control box & electronics assembly
│   │   ├── reactor/              # EC reactor assembly & electrode stabilizer
│   │   └── custom_ball_valve/    # Custom ball valve CAD (V2)
│   └── README.md
├── docs/
│   ├── TeamSyntropy_Final_Report.pdf
│   ├── TeamSyntropy_Final_Presentation.pdf
│   ├── TeamSyntropy_Final_Presentation.pptx
│   ├── TeamSyntropy_Project_Pitch.pptx
│   └── README.md
└── media/                        # Diagrams, CAD renders & prototype photography
```

> **Note on Demo Video:** Raw prototype demo videos exceed GitHub's standard file size limits and are excluded from this repository. Add the demo video (`EDP_QuickDemo.mp4`) as a **GitHub Release** asset or external link when publishing.

---

## Cost Summary

- **TRL-4 Prototype Build Cost:** **71,501 LKR** (self-funded: Hardware 47.6%, Electronics 38.9%, Plumbing 11.9%, Mixed 1.6%)
- **Estimated Optimized Manufacturing COGS (1,000+ units):** **~33,000 LKR (~USD 98)** per unit
- **Estimated Retail Price:** **~60,000–70,000 LKR** — competitive with entry-level RO purifiers in Sri Lanka

---

## Future Improvements

- Redesign the EC reactor to minimize floating scum accumulation and improve mixing homogeneity (scaling 1 L → 5 L while maintaining surface-area-to-volume ratio).
- Explore perforated/punched electrode geometries for higher coagulation efficiency.
- Add inlet **pH monitoring** (PCB provisions already included) and a **cation-exchange resin filter** as redundant protection against aluminum overdosing.
- Replace the manual sludge blowdown valve with a **motorized ball valve** driven by one of the spare relay channels.

---

## Team Syntropy

EN 1190: Engineering Design Project — Department of Electronic and Telecommunication Engineering, University of Moratuwa

| Member | Role & Contributions |
| :--- | :--- |
| **Malka Wickramarathna** ([@malkawickpjt](https://github.com/malkawickpjt)) | *Team Leader* — Research & purifier design, enclosure design, circuit & schematic design, component selection, documentation, procurement, integration & testing |
| **Hirudith Wijendra** | PCB design, PCB soldering, circuit & schematic design, component selection, documentation, procurement, integration & testing |
| **Chenul Wijerathna** | Purifier design, enclosure design, circuit & schematic design, component selection, documentation, procurement, integration & testing |
| **Thisura Rupasinghe** | PCB design, circuit & schematic design, component selection, documentation, procurement, integration & testing |

## Acknowledgements

We gratefully acknowledge **Dr. Ajith Pasqual** (EN 1190 course coordinator), **Ms. Amali Hettige**, **Mr. Sagara Kavindra**, **Dr. Jalitha Thinnaarachchi** (Consultant Nephrologist), **Prof. Lalith Rajapakse** (Dept. of Civil Engineering), **Prof. Dilhara Sethunga** (Dept. of Chemical and Process Engineering), and the technical officers, laboratory assistants, and staff of the **University of Moratuwa**.
