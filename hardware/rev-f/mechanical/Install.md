# Shop32 DIN mounting

**Prototype fit check.** The 200 × 150 mm PCB mounts on four insulating supports above a removable DIN plate. The assembly faces the cover. Use the [full-size plate template](M1-Plate-drill.svg) or [editable R12 DXF](M1-Plate-drill.dxf) for the four holes. The [panel layout](M2-Panel-layout.svg) shows where to leave room for cables. Dimensions are in millimetres.

## Shopping list for one enclosure

| Qty | Item | Selection |
|---:|---|---|
| 1 | [QILIPSU QL-413118PTH](https://qilipsu.com/product-237.html) | Clear hinged cover, 410 H × 310 W × 180 D. Includes a [268 W × 367 H mounting panel](https://qilipsu.com/data/attachment/202509/24/8205931a139689dacde246ba5ef9f511.jpg). Verify the actual model and dimensions. |
| Optional | [Mean Well MDR-20-5](https://www.meanwell.com/Upload/PDF/MDR-20/MDR-20-SPEC.PDF) | Locate in a separate suitable mains cabinet. Run a restrained, short DC pair to X9. |
| 1 | [Winford DINR135-025](https://www.winford.com/products/dinr135.php) | Slotted steel rail, 250 long, TH35 × 7.5. |
| 1 | [Winford DINP05-8060A-1](https://www.winford.com/products/dinp05-8060a.php) | Solid FR4 adapter, 203.2 W × 152.4 H × 3.175 thick, with two DINM23 steel clips. |
| 4 | [Würth 970120365](https://www.we-online.com/components/products/datasheet/970120365.pdf) | M3 through-threaded plastic supports, 12 long and 6 across flats. These support the carrier at H1–H4. |
| 4 each | M3 × 6 and M3 × 8 insulating pan-head screws | Short screws through PCB, long screws through plate. Use heads no larger than 7 across. |
| 3 sets | Rail fixings | Low-profile M5 machine screws, washers spanning the slots and locking nuts. Choose length after measuring behind the panel. |
| As fitted | Mounting and cable hardware | Wall anchors suited to substrate, jacket clamps and rated entries for 7 or 8 field cables, 5 V input, Ethernet and optional USB service. Select split fittings for preterminated leads where needed. |

## Fit the hardware

1. Disconnect power and field cables. Remove the backpanel and work with the electronics set aside. Center the rail horizontally on the backpanel, with its centerline **183.50 down from the top** and left end **9.00 from the left**. Transfer two outer slots and one near the middle. Check screw heads clear the clips and rear fasteners clear the box. Deburr and remove all debris. [Rail drawing](https://www.winford.com/products/cad/dinr135-xxx.pdf)
2. Print M1 on US Letter landscape at 100%. Check its 100 mm reference and both center spans with a ruler. Confirm the PCB’s Ø3.2 corner holes match. Mark the plate front, remove the clips and have the bare FR4 machined with suitable dust control. **Drill four Ø3.4 through holes in the adapter only.** From the front upper-left corner use X = 7.1 and 196.1 rightward, Y = 6.7 and 145.7 downward. The two spans are 189 × 139. The DXF uses mm with Y up from the lower-left corner. Only layer `DRILL_3P4` contains the four drilling circles.
3. Refit the clips in their outer positions with the original hardware, fixed hooks up and sliding ends down. Install the four 12 mm supports. Center the board with 1.6 side margins and 1.2 top and bottom margins. The eight inner mounting holes serve the two PWM modules. Keep their fasteners and solder tails clear of the plate and clip screws. Check that all screws seat without bottoming and that the PCB stays flat.
4. Clip the assembly to the centered rail and check both latches. Check lift-and-pivot removal before wiring. Support the board locally while inserting modules or tightening field terminals. Use the actual wall feet to transfer mounting points.

## Fit checks before cutting cable entries

- **Rear hardware.** The [Winford plate drawing, revision A](https://www.winford.com/products/cad/dinp05-8060a-1_rev_a_dwg.pdf) places the highest clip feature 1.28 in below the top and the fully extended slide 1.20 in above the bottom. M1 reserves Y = 32.5–122.0 across each outer 25.4 mm strip. Closest new hole center to that reserved area is 23.7 mm, leaving **20.2 mm** with a 7 mm screw head. Confirm free travel on the actual clips.
- **Height and depth.** The [DINM23 drawing](https://www.winford.com/products/cad/dinm23_rev_a_dwg.pdf) puts the rail center about 74.65 below the top of the plate. The PCB has about **110 mm above and 107 mm below** to the panel edges. Estimated projection from backpanel is 7.5 rail + 12.7 to plate face + 12 supports + 1.6 PCB + 26 parts = **59.8 mm** before cables for an assumed 26 mm component stack. Add any extra height of the PoE daughterboard. The carrier uses the existing 189 × 139 corner pattern. Check the actual cover, panel, lid hardware, cable bends and service access.
- **Power and data.** The centered PCB starts 34 mm from the panel left. Position X9 by the left wall with room to loosen both screws and dress the DC lead away from the rail clips. The upper contact is 1 / GND and the lower is 2 / +5 V. The pin centers are roughly 39 mm from panel left, 126 and 130 down from panel top. Keep the USB-C service lane on the selected host free on either host. Route the **S3 Ethernet lead up** alongside the underside USB-C service lane. Route **narrow P4 Ethernet down**. Transfer cable entry locations with actual cables fitted. The A3 layout is a clearance drawing.
- **Field cables.** Bring three four-pair cables to X5-X7 above and four to X1-X4 below. X8 can accept a fourth upper cable for the spares. Independently restrain each jacket and check access to the terminal screws before closing the cover. Keep the 32 returns separate.
- **Optional power supply.** Have an electrician provide a separate, suitable mains enclosure and follow the [MDR installation instructions](https://www.meanwell.com/Upload/PDF/MDR%20DIN%20rail.pdf), including protective earth, vertical orientation, clearances and upstream protection. Keep AC outside the control enclosure. The product's IP rating alone does not establish suitability for mains equipment or an enclosure rating after modifications. Verify cable classification, bonding, strain relief and temperature in service. See [bench plan](../Bench-plan.md).


## Rev F service access

Use the controller’s matched PoE module for primary power. Keep JP1 and JP2 open and fit JP3 1–2. No line supply is needed inside the control cabinet. For backup with X9, de-energize all inputs, remove PoE and USB, then fit JP1, open JP2 and move JP3 to 2–3. Return JP3 to 1–2 and remove JP1 before using USB alone. F1 and D33 are now beside the S3. Keep the USB-C plug and its overmold clear of X9 and JP1. Do a plug test before drilling the box. A Wi-Fi connection needs independent power after loss of PoE and an S3 or other radio-equipped host. The narrow P4 has no Wi-Fi. Never put the PoE feed onto X9.

Check OLED visibility and access to SW1 and SW2. The S3 BOOT and RESET buttons face the carrier. If inaccessible, disconnect all power and remove the host for USB service. These are PCB controls inside the enclosure. No external door cutouts are provided for them. Test the S3 antenna with the actual lid, rail and wiring. Allow room for the PoE board on the selected host and service loops at both ends. Do not cut panel ports to match the P4 render alone.

## Optional external full-bright control

JP4 is beside the status switch. With all power disconnected fit a shunt, or replace it with a short two-conductor insulated lead to a maintained, isolated dry contact. Use a contact suitable for at least 0.5 A DC at 3.3 V and provide strain relief and a service loop. The loop carries the optical LED supply, about 0.2 A nominal when all 32 inputs conduct. Never apply external power, ground or a DIM lead here. Keep it inside the low-voltage cabinet and clear of the antenna and field terminals.

Label the panel **NORMAL** for closed and **FULL** for open. An open loop releases both banks regardless of software. Set SW1 by continuity before applying power. In NORMAL it joins 1–2 and 6–5. Either open override wins. Closing both resumes the last live command immediately. This override does not disconnect fixture power or guarantee emergency lighting.
