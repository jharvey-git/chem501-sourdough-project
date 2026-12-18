# Sourdough Sensing

## **Remote gas sensing of sourdough fermentation using a Nicla Sense ME.**

CHEM501 Project - University of Liverpool - Jack Harvey & Harri Evans

## **Background**
Fermenting microbes in a sourdough starter release VOCs such as ethanol and acetic acid. This project aims to determine if a Nicla Sense ME can sense these gases in an enclosed space when compared to just flour and water which hasn’t been inoculated with sourdough starter.

## **Data Flow** 
Nicla Sense ME ⇒ MKR WiFi 1010 ⇒ MQTT ⇒ Python (CSV Logger) ⇒ SQLite (⇒ Analysis (Plots))

## **Quick Start Guide**
Everything needed to run this project for yourself is in the `Use_Me/` folder:
- `sourdough_10_simple_freeze_reboot/`: The final Arduino sketch for the Arduino MKR WiFi 1010.
- `sourdough_logger_07_final.ipynb`: The final python MQTT logger script which saves each run CSV and metadata back into the `Use_Me/` folder.
- `sourdough_csv_to_sqlite.ipynb`: This script builds the SQLite database `sourdough.db` from the CSVs in the folder for you.
- `sourdough_data_plotter.ipynb`: This notebook plots R/R0 vs time and R/R0 vs humidity for your comparison. 

Note: These are copies of the final versions, the other folders show development of the code and store our project data.

## **Contents**
- `Use_Me/`: Outlined above.

- `Arduino_Scripts/`: Contains the entire sketch version history for the Arduino MKR WiFi 1010, with the final version being `sourdough_10_simple_freeze_reboot`. Early iterations are included to show development. `hsourdough_4t` / `hsourdough_8t` are alternative sketches used in early trials by Harri. 

- `Python_Data_Logger_Scripts/`: Contains the version history of the python logger notebooks, with the final version being `sourdough_logger_07_final.ipynb`. Versions 01 and 02 log sensor data over USB, while versions 03 to 07 (final) log over MQTT. hsourdough_logger_3t/4t/8t are early logger scripts from Harri. 

- `Data/`: 
   - Contains the raw CSVs files (format `sourdough_<run_id>`) for each run with its associated metadata stored in `sourdough_runs_metadata.csv`.
   - It contains the SQLite database `sourdough.db` and the script used to store the CSVs in the database `sourdough_csv_to_sqlite.ipynb`.
   - It also contains `sourdough_data_plotter.ipynb` which is used for generating plots of runs carried out in the unpowered fridge.
   - `sourdough_dataplotter_1.0.ipynb` plots gas, temp and humidity for a run on one plot. 
   - Lastly it also has subfolder `Pilot_Trial_CSVs/` which contains raw data from early trials, before the logging format was established. 

- `requirements.txt`: List of Python packages to pip install. 

## **Experimental Set-up Requirements** 

![Set-up inside an unpowered fridge compartment](Sourdough_Sensing_Set-up.png)

### **Physical**
- Nicla Sense ME
- Arduino MKR WiFi 1010
- ESLOV cable connecting Nicla and MKR
- Micro USB cable for uploading sketches and powering the MKR
- Power source: Li-Ion Battery Pack or USB Wall Plug
- Gently sealable container (e.g. unpowered fridge top compartment ~ H18 x W36 x D18 cm)
- Small secondary (unsealed) container (e.g. 160 mL glass dish - H6 x W8.5 x D8.5 cm)
- Flour (this project used "Tesco Strong White Flour")
- Water (any chlorine-free bottled water)
- Active sourdough starter (ours is named Paul)
- Weighing scales for measuring flour, water and starter weights. 

### **Digital**
- MQTT broker
- Python 3.9 or newer 
- Arduino IDE
- Jupyter kernel (e.g. Visual Studio Code for running .ipynb notebooks)

## **Step by Step Walkthrough**

1. Open a terminal and run the following commands. 

*This will download the repo, open it, and pip install the python requirements.*

```bash
git clone https://github.com/jharvey-git/chem501-sourdough-project.git
cd chem501-sourdough-project
pip install -r requirements.txt
```
Ensure the subsequent notebooks are run inside the same environment that the requirements were installed in. 

2. Ensure the following boards have been installed via your Arduino IDE:
   - Arduino Mbed OS Nicla Boards
   - Arduino SAMD Boards

3. Install the following libraries in the Arduino IDE:
   - ArduinoMqttClient
   - Arduino_BHY2
   - Arduino_BHY2Host
   - WiFiNINA

4. In `Use_Me/sourdough_10_simple_freeze_reboot/`, create `arduino_secrets.h`:
   ```c
   #define SECRET_SSID   "your-wifi-name"
   #define SECRET_PASS   "your-wifi-password"
   #define SECRET_SERVER "your-broker-address"
   ```

5. Upload `sourdough_10_simple_freeze_reboot.ino` to the Arduino MKR 1010.

6. Open the Serial Monitor in the Arduino IDE (baud rate 115200), it should print the following:
   - 'WiFi connected' and 'MQTT connected'
   - Followed by lines repeated as follows (example values shown):
    ```
    Gas: 12345 | Temp: 22.22 | Hum: 50.00
    ```

7. Use an MQTT client (e.g. MQTT Explorer) to check that the topics are publishing to the broker. 

8. In `Use_Me/`, create `server_secrets.py` containing `broker = "your-broker-address"`.

9. Place the running sensor in the empty sealed container, open `Use_Me/sourdough_logger_07_final.ipynb`, update the "LOCATION" according to your set-up.

10. Run the cell and enter the metadata as prompted and let it record a 20–30 min baseline.

11. Add your sample, close the container and press enter, log for at least 3 hours, and press **Interrupt** to stop the run. 

12. The logger will save CSVs `sourdough_<run_id>.csv` and `sourdough_runs_metadata.csv` with the run data and metadata into `Use_Me/`.

13. Run `sourdough_csv_to_sqlite.ipynb` in the same directory to generate `sourdough.db` from the CSVs. 

14. **Optional:** Run `sourdough_data_plotter.ipynb` to plot and save (PNGs) R/R0 vs time and R/R0 vs humidity. See the results and conclusions section below for example plots from our data. 

## **Troubleshooting**

If you encounter these specific issues, try these troubleshooting steps:

- Arduino MKR WiFi 1010 is not appearing in the IDE COM port list: 
   - Try unplugging and reconnecting the USB. 
   - Try a new USB cable.

- `sourdough_10_simple_freeze_reboot.ino` is not compiling in the Arduino IDE. 
   - Ensure no accidental edits have been made to the cloned file which may cause a syntax error.

- `WiFi failed` error message in the Serial Monitor:
   - Check that your WiFi SSID and password in your `arduino_secrets.h` file are correct.  

- `MQTT failed` error message in the Serial Monitor:
   - Check that your broker address in `arduino_secrets.h` is correct and the port is 1883. 

- Sensors are printing `0` to the Serial Monitor:
   - The final arduino sketch is set up to restart any sensor that reads zero so wait 2-3 minutes to see if this resolves itself. If not, check the ESLOV cable is in place correctly. If so, click the reset button on the Nicla Sense ME (while powered on), re-upload the sketch and restart the run. 

- `Gas frozen for 3 min - restarting`: 
   - The gas value was frozen for 3 minutes, which correctly triggered the MKR to restart. It is normal for this to happen occasionally throughout a 3 hr run. `sourdough_logger_07_final.ipynb` keeps track of these events as `freeze_restart` and the gas value reading from the same minute will be dropped from the `readings_clean` SQLite view. If this happens repeatedly, check the ESLOV and USB cables are in place correctly. If so, click the reset button on the Nicla Sense ME (while powered on), re-upload the sketch and restart the run.  

## **FAQs**

**Why normalise the gas resistance readings?** 
Background gas resistance varies between days and environments so readings are divided by a baseline (R/R0) acquired right before the fermentation run for more sensible comparison between runs.

**Why does the normalised resistance drop?** 
The BME688 gas sensor resistance drops when reducing gases (such as VOCs produced by a fermenting sourdough starter) are present.

**Is it just humidity?** 
Humidity also lowers the BME688 gas sensor resistance but at every recorded humidity the starter's normalised gas resistance is below the controls. 

**Why doesn't the final sketch use the BSEC sensor?** 
Early versions recorded BSEC sensor data but this impacted the raw gas resistance from the BME688 so was ultimately dropped. The formal runs all used the same sketch and collected only gas resistance, temperature and humidity, which enabled like for like comparison between runs. 

**Why does the Arduino sketch restart itself?** 
In early trials the Nicla would regularly freeze and the repeatedly send stale values. The final sketch restarts the MKR if the gas value doesn't change for 3 minutes, which resolved the stale value errors. These restarts are tracked by publishing them to the MQTT as sourdough/status and recorded in the CSVs as freeze_restart events. 

## **Results and Conclusions**
![Normalised gas resistance vs time](Data/formal_normalisedgasres_vs_time_scatter.png)

It is clear from the normalised gas resistance plot that the gas resistance of the Nicla’s BME688 gas sensor drops faster in the presence of an active starter. (31-42% drop in 15 min for starter vs with 2-8 % drop for the control)

![Normalised gas resistance vs humidity](Data/formal_normalisedgasres_vs_humidity_box.png)

The humidity plot shows that even though gas resistance drops as the humidity increases in the container, the resistance is always lower in the presence of an active starter, thus indicating the starter is releasing reducing gases (VOCs) relative to the control. 

## **Limitations**
- Only five formal runs were included in the formal comparison of those performed in the unpowered fridge, further runs required for statistical testing.
- The BME688 raw gas resistance value responds to all reducing gases and does not identify gases.
- Temperature data collected but its impact was not analysed in the scope of this project.
- No comparison between the data collected in different sealed environments, i.e. between the unpowered fridge and the 3L container. 

## **References**
- Sourdough VOC production: https://doi.org/10.3390/foods9121837
- BME688 Gas Sensor: https://www.bosch-sensortec.com/products/environmental-sensors/gas-sensors/bme688/
- Nicla Sense ME Cheat Sheet: https://docs.arduino.cc/tutorials/nicla-sense-me/cheat-sheet/ 
- BME688 Gas Resistance Normalisation: https://doi.org/10.3390/s25237102 

## **Author Contribution Statement** 
Jack Harvey
- Arduino MKR Scripts Versions 1-10
- Python Logger Versions 1-7 
- Python CSV to SQL script 
- Individual poster python plotting script (Formal - R/R0 vs Time (Scatter), R/R0 vs Humidity (Box/Whisker Plot)) (Trial - R/R0 vs Time (Line))
- README.md and requirements.txt
- Final trial and formal CSV data files in the unpowered fridge top compartment from 1st-9th December 2026 
- Example pilot trial CSV data files from 16th-25th November 2026

Harri Evans
- Arduino MKR Scripts 4t & 8t
- Python sourdough_logger_8t/4t/3t
- Python sourdough_dataplotter_1.0
   - Normalised and non-normalised plots
- All CSV data from 2026/12/10 - 2026-12-14 (3L container)
   - Earlier trial data (all starting in hsourdough)
