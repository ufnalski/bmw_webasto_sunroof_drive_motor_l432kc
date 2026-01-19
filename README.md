# BMW (2012+) sunroof drive motor unit by Webasto [STM32L432KC]
The part number is [7316535](https://allegro.pl/listing?string=7316535) by [Webasto](https://www.webasto.com/en-int/roof.html). 

![Webasto sunroof motor in action](/Assets/Images/bmw_webasto_sunroof_actuator_in_action.jpg)

> [!TIP]
> Hall sensors similar to the one in the [Tesla Model Y (2022) window lift motor unit](https://github.com/ufnalski/tesla_model_y_window_lift_motor_l432kc), but this time we get a complete quadrature interface. Marking on SOT-23-3 is 575K 4325.70 - so far I've failed to track down the datasheet.

# Pinout

| Pin # | Signal            |
|:-----:|:-----------------:|
| 1     | Motor terminal A1 |
| 2     | Motor terminal A2 |
| 3     | Encoder channel A |
| 4     | Encoder GND (COM) |
| 5     | Encoder channel B |
| 6     | Not connected     |

![Webasto sunroof motor unit pinout](/Assets/Images/bmw_webasto_sunroof_motor_pinout.jpg)

> [!NOTE]
> A thermal protection is added using [MCP9808](https://www.microchip.com/en-us/product/mcp9808) - an obvious overkill (a simple thermistor would be enough). The actuator is not intended for the S1 operating mode[^1]. The drive automatically resumes normal operation after the temperature drops below a predefined level - the implemented logic includes a hysteresis.

[^1]: [4 Duty Cycles for Motors Engineers Need to Know](https://www.kebamerica.com/blog/4-types-of-motor-duty-cycles-every-engineer-should-know/) (KEB)

# Missing files?
Don't worry :slightly_smiling_face: Just log in to MyST and hit Alt-K to generate /Drivers/CMCIS/ and /Drivers/STM32L4xx_HAL_Driver/ based on the .ioc file. After a couple of seconds your project will be ready for building.

# Similar actuator unit
A similar [part](https://allegro.pl/listing?string=9929003888) from [Nidec](https://www.nidec.com/en/corporate/network/factory/nma_poland_p/) with the identical pinout from BMW 4 Series (G26) Gran Coupe (2023):

![Nidec sunroof motor unit](/Assets/Images/bmw_nidec_sunroof_actuator.jpg)
![Nidec sunroof motor unit pinout](/Assets/Images/bmw_nidec_sunroof_actuator_pinout.jpg).

# Call to action
Create your own [home laboratory/workshop/garage](http://ufnalski.edu.pl/control_engineering_for_hobbyists/2025_dzien_popularyzacji_matematyki/Dzien_Popularyzacji_Matematyki_2025.pdf)! Get inspired by [ControllersTech](https://www.youtube.com/@ControllersTech), [DroneBot Workshop](https://www.youtube.com/@Dronebotworkshop), [Andreas Spiess](https://www.youtube.com/@AndreasSpiess), [GreatScott!](https://www.youtube.com/@greatscottlab), [bitluni's lab](https://www.youtube.com/@bitluni), [ElectroBOOM](https://www.youtube.com/@ElectroBOOM), [Phil's Lab](https://www.youtube.com/@PhilsLab), [atomic14](https://www.youtube.com/@atomic14), [That Project](https://www.youtube.com/@ThatProject), [Paul McWhorter](https://www.youtube.com/@paulmcwhorter), [Max Imagination](https://www.youtube.com/@MaxImagination), [Nikodem Bartnik](https://www.youtube.com/@nikodembartnik), [Stuff Made Here](https://www.youtube.com/@StuffMadeHere), [Mario's Ideas](https://www.youtube.com/@marios_ideas), [Aaed Musa](https://www.aaedmusa.com/), [Haase Industries](https://www.youtube.com/@h1tec), and many other professional hobbyists sharing their awesome projects and tutorials! Shout-out/kudos to all of them! Promote [README-driven learning](http://ufnalski.edu.pl/proceedings/sene2025/Ufnalski_PE_formatted_SENE_2025.pdf) :sunglasses:

> [!WARNING]
> Electric motors - do try them at home :exclamation:

220 challenges to start from: [Control Engineering for Hobbyists at the Warsaw University of Technology](http://ufnalski.edu.pl/control_engineering_for_hobbyists/Control_Engineering_for_Hobbyists_list_of_challenges.pdf).

Stay tuned!
