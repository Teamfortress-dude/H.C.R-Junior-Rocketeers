# H.C.R-Junior-Rocketeers
A small event to introduce amateur rocketry to Indonesian students. Students get to design, build, assemble, and launch their very own model rockets. In Indonesia, model rocketry is super niche. It is so niche to a point that you need to fabricate or import all components that you could normally buy in North America like motors, rocket tubes, parachutes, etc. Since this creates a very steep (and dangerous) learning curve for students my age or younger to get into amateur rocketry, I decided to use the knowledge on amateur rocketry that I have accumulated over the past year to give students exposure to the fun and fascinating world of rocketry.

The event consists of a max of 24 students. These students will be divided into 6 random groups of 4, and each team will need to design a rocket using the software "OpenRocket."

To make this as beginner-friendly as possible, I will be providing pre-made KNSB rocket motors, giving them access to my 3D printer to ensure precise and safe structural parts, providing a flight computer for altitude tracking and recovery, and giving them a competition to see which team has the best rocket design (measured by peak altitude).

<img width="3780" height="1890" alt="H C R (Banner Landscape) (1)" src="https://github.com/user-attachments/assets/e8f96800-22fa-42a8-ad0f-1fa01424daef" />

# HermitCrabMini-1
This is a very simple flight computer all being run by an ESP32-C3-SuperMini with a built-in OLED screen. To track altitude, this computer uses a BME280 barometer to track outside air pressure. Additionally, an MPU6050 is used to measure acceleration to trigger both fuselage separation and altitude tracking. The rockets should be lightweight enough that a simple fuselage separation is enough to create drag for a safe landing. To separate the fuselage, an ES08MA micro servo is used to push the fuselage apart. This all gets powered by a 110 mAh 3.7v LiPo battery. To ensure the servo doesn't stall and the current draw doesn't restart the ESP32 mid-flight, a 5v boost converter is added between the battery and servo and a 100 uF capacitor is added between the battery and the ESP32.

The code should in theory do the following. Data logging will only begin once the MPU6050 senses an acceleration faster than 3g. Once it has sensed that, the BME280 will begin altitude tracking. The MPU6050 will also track the acceleration. If acceleration drops below 1.5g, fuselage separation is triggered, and altitude tracking stops. Altitude will be displayed on the mini OLED screen so you do not need an external device. You press the RST button on the ESP32 to restart. 

There isn't really a strict way to mount these parts as, like, I intend to just solder with wires and shove them into the servo mount. The only thing that needs mounting is the servo, and the whole servo mount screws into the rocket body.

<img width="317" height="464" alt="image" src="https://github.com/user-attachments/assets/026b00b5-7c71-4870-bb09-ef209fbdbf71" />

<img width="711" height="694" alt="image" src="https://github.com/user-attachments/assets/7d589215-d953-42ba-b6ba-c820b4cc8c50" />

# LarperMini-2 Rocket Motor
This is a small D-Class KNSB rocket motor. These steps are generalizations and I will need to actually do these steps with the actual parts before I can confrim that these are the following steps to make one. I used the following video as a reference https://youtu.be/XPA2Fx6TWfw?si=UQyPOnXqP6JF_tlk. Additionally, this assembly does not go into full detail for the KNSB casting as it requires a lot of experimentation before I can get a definite answer specifically for the PET-CF17 insulators.

1. Take a piece of 3/4" Rucika JIS PVC piping and cut it to a length of 6.25 cm.

2. Now take 1 3/4" Rucika JIS PVC pipe end cap and drill a 7 mm hole in the middle of it.

3. Now use the 3D-printed mould and add 4 M3x14x08 steel washers to the throat. This is to prep for casting.

4. Use a glue gun to stick the divergent section to the drilled end-cap so the mould is secured.

5. Now take the prepared end cap and use PVC cement to bond it with the 3/4" PVC pipe.

6. After bonding, you can pour the mixed anchoring cement into the pipe so it submerges the 3D printed mould. Be sure not to overpour so the top of the convergent section is not covered. Wait for about 72 hours to let cement fully cure.

7. Once the cement has fully harden, you can glue a pull tag into the divergent section of the mould you can pull the whole divergent and throat mould. Afterwards, you can use the same pull tab to push out the convergent mould.

8. During the wait for the cement to cure, we can cast the KNSB propellant. Mix 14 grams of KNSB propellant (65/35 potassium nitrate/sorbitol with an additional 1% in total mass iron oxide) and heat until the mixture melts.

9. {repare the annealed PET-CF17 grain insulator and glue this insulator onto a smooth flat surface and attach the centering guide to the top of the insulator. Place the 9 mm coring rod into the center guide and pour 12.5 grams of KNSB (save the 0.5 for the igniter).

10. After letting the KNSB cure, you can insert it into the 3/4" pipe through the open end. Before inserting, you can apply a thin coat of RTV 40 silicone along the external face of the insulator. Now take the rear insulator and apply a thin coating of RTV 40 on one side. Place the side with RTV 40 onto the end section of the propellant grain to seal.

11. Now, take another 3/4" Rucika JIS PVC pipe end cap and use PVC cement to bond the cap to the open end of the 3/4" inch pipe to fully seal the combustion chamber.

<img width="455" height="809" alt="Screenshot 2026-12-13 232937" src="https://github.com/user-attachments/assets/ee7f7f5f-2c8e-4ca3-a99c-0847572acd3a" />

# TestRocket-1
This rocket is simply used to give an example to the students. All assembly is made with a 3D printer. Simply slide the upper fuselage with the lower fuselage once you have already screwed in the HermitCrabMini-1. Afterwards, you can place the LarperMini-1 into the aft section. One thing you need to be careful with though is the infill settings in your slicer to ensure mass balance is the same. The .ork file is also attached above so you can confirm mass balance.

<img width="533" height="836" alt="image" src="https://github.com/user-attachments/assets/ee6eb794-7a41-416e-acef-3a633e891b7c" />

# Igniter
This is a very simple igniter which uses a generic 12v DC relay with a built-in 433 Hz receiver and key fob. A 3s LiPo powers the relay and also acts as the primary electrical charge to heat up the nichrome wire. To make an igniter for this:

1. Take any cable of yours so long as it is above 21 AWG.

2. Take about 1-2 cm of 38 gauge nichrome wire and solder them onto the cables (similar to attaching a regular resistor).

3. Dip the nichrome wire into the leftover KNSB (heat it so the KNSB is liquid again).

4. Let it cure.

5. Attach this igniter to the igniter systemand you have a wireless igniter.

<img width="1582" height="485" alt="Screenshot 2026-12-14 211648" src="https://github.com/user-attachments/assets/3da4497f-ee87-4555-ac07-365b469699d9" />

# LaunchSystemMini-1
This is a simple launch pad for the small rockets. It consists of a 10 cm steel plate that is 1.2 mm in thickness. This plate fits onto a 3D-printed base. On this 3D-printed base, there is a hole where I can insert a 2 mm steel rod to act as the launch rod.

1. Print the base.

2. Drill a 1 cm hole in the center of the 10 cm steel plate.

3. Glue the plate into the base.

4. Cut 20 cm of the 2 mm steel rod.

5. Glue the rod into the hole on the base.

<img width="452" height="700" alt="Screenshot 2026-12-14 210707" src="https://github.com/user-attachments/assets/4988efba-73c4-48e9-a713-af25aab619aa" />
