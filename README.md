# Sourdough Sensing

## **Remote gas sensing of sourdough fermentation using a Nicla Sense ME.**

CHEM501 Project - University of Liverpool - Jack Harvey & Harri Evans

### Background

Fermenting microbes in a sourdough starter release VOCs such as ethanol and acetic acid. This project aims to determine if a Nicla Sense ME can sense these gases in an enclosed space when compared to just flour and water which hasn’t been inoculated with sourdough starter.

### **Data Flow** 
Nicla Sense ME -> MKR WiFi 1010 -> MQTT -> Python (CSV Logger) -> SQLite (-> Analysis (Plots))

### Contents
- `Arduino_Scripts/`: Contains the entire sketch version history for the Arduino MKR WiFi 1010, with the final version being `sourdough_10_simple_freeze_reboot`. Early iterations are included kept to show development. `hsourdough_4t` / `hsourdough_8t` are alternative sketches used in early trials by Harri. 

- `Python_Data_Logger_Scripts/`: Contains the version history of the python logger notebooks, with the final version being `sourdough_logger_07_final.ipynb`. Versions 01 and 02 log sensor data over USB, while versions 03 to 07 (final) log over MQTT.

- `Data/`: 
  - Contains the raw CSVs files (format `sourdough_<run_id>`) for each run with its associated metadata stored in `sourdough_runs_metadata.csv`.
  - It contains the SQLite database `sourdough.db` and the script used to to store the CSVs in the database `sourdough_csv_to_sqlite.ipynb`.
  - It also contains `sourdough_data_plotter.ipynb` which is used for generating plots.
  - Lastly it also has subfolder `Pilot_Trial_CSVs/` which contains raw data from early trials, before the logging format was etsablished. 

- `requirements.txt`: List of Python packages to pip install. 

### Set-up 

**Physical**
- Nicla Sense ME
- Arduino MKR WiFi 1010
- ESLOV cable for connecting Nicla and MKR

**Digital**
- MQTT broker
- Python 3.9 or newer 
- Arduino IDE
- Jupyter kernel (e.g. Visual Studio Code for running .ipynb notebooks)

```bash
git clone https://github.com/jharvey-git/chem501-sourdough-project.git
cd chem501-sourdough-project
pip install -r requirements.txt
```

#### **Arduino Steps:**

1. Install the following libraries in the Arduino IDE:
  - **ArduinoMqttClient**
  - **Arduino_BHY2**
  - **Arduino_BHY2Host**
  - **WiFiNINA**

2. In the same folder as `sourdough_10_simple_freeze_reboot/`, create `arduino_secrets.h`:
   ```c
   #define SECRET_SSID   "your-wifi-name"
   #define SECRET_PASS   "your-wifi-password"
   #define SECRET_SERVER "your-broker-address"
   ```

3. Upload `sourdough_10_simple_freeze_reboot.ino` to the Arduino MKR 1010.

4. Open the Serial Monitor in the Arduino IDE, it should print the following:
  - 'WiFi connected' and 'MQTT connected'
  - Followed lines repeated as follows (example values shown)
   ```
   Gas: 12345 | Temp: 22.22 | Hum: 50.00
   ```

5. Use an MQTT client (e.g. MQTT Explorer) to check that the topics are publishing to the broker. 

If your encounter issues, troublehsoot as follows:
- 
- 
- 

#### **Python Steps:**

1. Create `server_secrets.py` containing `broker = "your-broker-address"`.

2. With the sensor in the empty sealed container, open `sourdough_logger_07_final.ipynb` and run the cell. Enter the metadata as prompted details, record a 20–30 min baseline, then add the sample, close the container and press enter, log for atleast 3 hours, and press interrupt to stop. 

3. The logger will save CSVs `sourdough_<run_id>.csv` and  `sourdough_runs_metadata.csv` with the run data and metadata into the same directory.

4. Run `sourdough_csv_to_sqlite.ipynb` in the same directory to generate `sourdough.db` from the CSVs. 

5. Optional: Run `sourdough_data_plotter.ipynb` to plot and save (PNGs) R/R0 vs time, R/R0 vs humidity and trial R/R0 vs time.

## FAQs

**Why normalise the gas resistance readings?** 
Background gas resistance varies between days and environments so readings are divided by a baseline (R/R0) acquired right before the fermentation run for more sensible comparison between runs.

**Why does the normalised resistance drop?** 
The BME688 gas sesnor resistance drops when reducing gases (such as VOCs produced by a fermenting sourdough starter) are present.

**Is it just humidity?** 
Humidity also lowers the BME688 gas sensor resistance but at every recorded humidity the starter runs normalised gas resistance is below the control. 

### Conclusions
It is clear from the normalised gas resistance plot that the gas resistance of the Nicla’s BME688 gas sensor drops faster in the presence of an active starter. (31-42% drop in 15 min for starter vs with 2-8 % drop for the control)

The humidity plot shows that even though gas resistance drops as the humidity increases in the container, the resistance is always lower in the presence of an active starter, thus indicating the starter is releasing reducing gases (VOCs) relative to the control. 

### Limitations
- Only five formal runs were included in the final comparison, further runs required for statistical testing.
- The BME688 raw gas resistance value responds to all reducing gases and does not identify gases.
- Temperature data collected but its impact was not analysed in the scope of this project.
