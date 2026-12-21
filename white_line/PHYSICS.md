# The White Line · 0.7.0

Press **J** at departure to try the Gardens approach. It runs the normal simulation up to 1 km before the first chamber in lane 75. Watch the cross force climb, pass through zero at the midpoint and reverse as the craft lines up with the receiving tiles. **R** returns to departure.

## What holds you up

The game assumes a 1,200 kg craft including its occupants. Vectored thrusters can point independently of the cabin, even when the cabin rolls upside down. They supply continuous lift across the gap. Without that support, gravity would pull the craft below the opening.

The controller computes the force needed to follow the path at 120 Hz. Gravity always points down in the world. The tube contains thin, still air with density 0.02 kg/m³. The effective drag area is 0.6 m².

    gravity = (0, -9.80665, 0) m/s²
    drag = -0.5 × density × drag area × |velocity| × velocity
    thrust = mass × (acceleration − gravity) − drag

This uses [Newton's second law and the vector balance of forces](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/thrust-to-weight-ratio/). The game uses ideal tracking and checks required thrust against a 26 kN rating. The rating is a design budget and display scale. The model does not simulate engine saturation or failure, fuel, cabin rotation dynamics, individual restraints or human tolerance. The numbers describe the simulated vehicle and cannot establish passenger safety.

## Reading the instruments

- **SET** is the requested forward cruise speed in km/h. Up and Down change it by 36 km/h. The speedometer shows total speed including motion around the tube and across the chamber.
- **kN** is the magnitude of the thruster force. Level hover needs 11.77 kN. The bar shows the proportion of the 26 kN rating in use.
- **g** is the magnitude of acceleration relative to free fall, divided by standard gravity. Hover reads 1.00 g even on the ceiling. The direction of the load relative to the rider changes with the lane.
- **Cross force** is net force along the line between the tunnel centers. Positive means accelerating toward the destination. Negative means removing sideways speed. A vertical transfer uses gravity as part of this force.

## Approaching a junction

Lane changes accelerate and brake around a circle of radius 197.6 m. The model includes the inward acceleration from that motion, the curvature of each lane and the changing direction of forward travel. The curves flatten at both mouths. Cruise is limited to 200 m/s, with lower limits for bends. The approach planner leaves room to brake for the largest available exit so the driver can still change their mind.

Steering settles before launch. When **Lane lock** appears, the craft holds its actual position on the circumference. Late lane requests wait until touchdown. The last few seconds also commit the launch speed, with a minimum transit speed of 10 m/s. Changes to the cruise setting then take effect on the other side.

## Crossing the gap

For a gap of 1,200 m and forward speed v, the crossing takes T = 1,200 / v seconds. The craft moves forward at constant speed. For elapsed fraction u = t / T and displacement D between the tunnel centers, the transverse displacement is

    D × (10u³ − 15u⁴ + 6u⁵)

Both transverse velocity and acceleration vanish at the endpoints. The first half builds sideways momentum and the second half cancels it. The peak acceleration is 10|D| / (√3 T²) and peak jerk is 60|D| / T³. The planner allows 4 m/s² and 1.6 m/s³ respectively, with a 1% speed margin. A straight crossing needs no sideways push.

The Gardens transfer shifts 510 m in 27.41 s at 157.6 km/h forward. Peak net lateral force is 4.70 kN. The simultaneous upward support and drag compensation bring thrust to about 12.68 kN and the felt load to 1.08 g.

## Verification

Run `godot --headless --script res://tests/white_line.gd` from the project root. The suite checks every incoming path, lane and three launch speeds, plus approach braking, force balance, pause, queued controls, the Circle seam and four complete drives. The speed-limited routes take roughly 42–44 minutes of simulated time at maximum cruise.
