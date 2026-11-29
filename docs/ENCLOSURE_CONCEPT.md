# Enclosure concept (not dimensioned)

This concept reserves functional areas only. It is not a CAD model, print-ready design, or mains enclosure approval.

## Layout intent

- **Front:** DPS5005 display and encoder remain intact and accessible; output terminals have clear polarity labels and finger-safe spacing; physical output disconnect is prominent and directly accessible. No display desoldering is planned.
- **Internal power zone:** keep ATX supply metal enclosure closed and retain its designed airflow. Route its original cable bundle to a protected distribution region; strain-relieve and isolate it from low-voltage signal wiring.
- **Converter zone:** place boost/DPS boards with free heatsink airflow, service access and separation from ESP32 antenna and sensitive sensor wiring. The final fan direction and vent openings require measurement.
- **Control zone:** ESP32, fused 5VSB regulator and isolated communications path remain accessible without crossing the high-current power path.
- **Rear:** protected input power path and cable entry, fan exhaust/intake determined by thermal testing, and service access that cannot expose mains circuitry.

## Measurements required before CAD

Record the outer dimensions, board outline, mounting-hole coordinates, heatsink height, connector keep-outs, cable bend radii, fan thickness, vent clearance and ATX enclosure dimensions. The user's earlier board measurements (overall approximately 6.9 cm with a 6.2 × 5.6 cm mounting area) are provisional until measured with a ruler/caliper. Fan width is reported to match the boost heatsink but is not yet measured.

Keep the PSU enclosure intact. Validate airflow, component temperature and clearances under staged safe loads before closing an enclosure. Design covers and guards for terminals, fuse and disconnect access without obstructing cooling.
