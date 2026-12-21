# The White Line · 0.8.0

- **Space** departs from rest. Default cruise is 2,340 km/h. Acceleration takes about 3 minutes 37 seconds.
- **F** starts a drive already moving at 3,600 km/h. This is an initial condition available only at departure.
- **J** starts 8.5 km before the first open gap at 2,340 km/h. Try lane **75** for Gardens (the default), **25** for Circle, or **00** to go straight. Type the two digits before pressing J.
- **R** returns to departure. Up and Down adjust cruise by 180 km/h. Space pauses and resumes.

## Dimensions and route

There are 100 lanes around the entire inside of an 800 m bore. Each spans about 25.13 m at the tile surface. The craft rides 2.4 m above it. A through trip covers 3,000 axial kilometres plus the extra distance around bends and across the tube. The Circle wraps at the 1,000 km mark. The nine forks and eight merges begin 150–160 km apart on the main line. Bypasses skip some of these junctions.

The speed limit is 1,000 m/s. The controller reserves part of that speed for steering and computes inward acceleration around the cylinder, longitudinal acceleration, and the effect of tunnel curvature in the chosen lane. The tightest main bends have a centerline radius of at least 512 km. At maximum speed the planned stop from cruise needs about 263 km, with 285 km available after the last junction. The bounds on forward acceleration, braking, steering and lateral guide acceleration are unchanged from 0.7.

## Through a junction

Choose the lane before stabilization begins. The controller leaves about ten seconds to stop moving around the wall. Once the lane is locked, new lane requests wait until the end of the guide. Each complex spans 50 km.

| Section | Axial length | What happens |
| --- | ---: | --- |
| Departure | 24.4 km | The colored tile strips diverge. Electromagnetic guidance builds sideways momentum. |
| Open gap | 1.2 km | Onboard jets support the craft and follow the transfer curve. |
| Reception | 24.4 km | The new tube bends back to the line and cancels sideways velocity. |

The simulation uses the same spatial curve as the tunnel meshes. For distance fraction u and displacement D between the lines, the transverse offset is

    D × (10u³ − 15u⁴ + 6u⁵)

The controller advances u by arc length so the sideways component is already included in the target speed. The derivative and second derivative give the local tangent and curvature. The transverse velocity and acceleration vanish at each end of the complex. At the receiving wall, the lane and its tangent already match the craft. Most of the lateral acceleration happens on the two guides, far from the open gap.

The Gardens line shifts 1,660 m. At normal cruise the open crossing takes about 1.85 seconds. At maximum cruise it takes about 1.20 seconds. Up and Down remain active on the guides. In the final five seconds before launch (at least 700 m), the controller commits to the jump speed. Later throttle requests resume on capture. The minimum committed speed is 50 m/s.

## Forces and instruments

The simulation assumes a sealed 1,200 kg vehicle, a nearly evacuated tube containing still gas at 0.00002 kg/m³, an effective drag area of 0.6 m², and constant world gravity. It calculates the force required for ideal path tracking at 120 Hz.

    gravity = (0, -9.80665, 0) m/s²
    drag = -0.5 × density × drag area × |velocity| × velocity
    force = mass × (acceleration − gravity) − drag

- **SET** is requested cruise in km/h. The speedometer includes all components of velocity.
- **kN** gives combined guidance and jet force. The bar compares demand with a 26 kN design rating. Hover requires 11.77 kN.
- **g** gives the magnitude of acceleration relative to free fall, divided by standard gravity. A stationary inverted craft still reads 1 g, with the load reversed relative to its cabin.
- **Cross force** is net force along the transverse displacement. A negative reading means the craft is shedding sideways speed.
- **Coils / Jets** shows load sharing. Jet contribution ramps up over the last 1.5 km of departure, reaches 100% in free space and tapers over the first 1.5 km after capture.

This is an idealized vehicle simulation. The model assumes power, magnetic coupling and propellant are available on demand. It does not resolve individual magnets, engine saturation, cabin rotation, shock waves, heat, planetary curvature or passenger safety. The 26 kN rating is checked in tests.

## Verification

Run `godot --headless --script res://tests/white_line.gd` to check 28 incoming paths × 100 lanes × three speeds, force sharing, wall clearance, late steering, pause, preview, rolling start, the Circle seam and four complete drives at the maximum cruise setting. The simulated trips from rest take about 57½ minutes. Run the script with a display and a local build directory to save the junction and driving views.
