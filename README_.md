# Public Transport Display
A public transport information system developed as part of the PA1484 software engineering course at Blekinge Institute of Technology.

The software runs on the LilyGO T4-S3 ESP32 platform and provides users with public transport departure information through the touch screen.

## Features
 - Public transport departure information in the Karlskrona area
 - Transport filtering
 - Station search
 - Departure status
 - Journey selection with recommended route
 - Touchscreen based navigation
 - Wi-Fi connectivity and Wi-Fi status
 - Automatic update of departure information
 - Persistent settings storage

### User stories implemented
- [X] US1.1: As a user, I want to see a starting screen displaying the project name, current program
version, group number, and members' names.
- [X] US1.2B: As a user, I want to see the departure screen showing departure data: departure time, line, destination, and departure status for any destinations in Karlskrona using live data from Trafiklab.
- [X] US2.1: As a user, I want to navigate between different screens by sliding a finger over the touchscreen.
- [X] US3.1: As a user, I want to access a settings screen.
- [X] US3.2C: As a user, I want to search and select different stops for US1.2B.
- [X] US3.3: As a user, I want to select a transport type (bus, train, ferry, and all) using a dropdown.
- [X] US3.4: As a user, I want to save my current settings as the default and have them restored when the device restarts.
- [X] US3.5: As a user, I want to reset my current settings to the stored default settings. Real-time Data Update
- [X] US4.1: As a user, I want the live departure data to update automatically in 60 seconds.
- [X] US4.2B: As a user, I want to manually refresh the departure data with a button in the settings screen.
- [X] US4.3: As a user, I want to see the current Wi-Fi connection and live data status on the settings screen.
- [X] US5.1: As a user, I want to access a journey selection screen.
- [X] US5.2B: As a user, I want to search for and select a starting stop and a final destination stop for US5.3.
- [X] US5.3B: As a user, I want to see the top matching journey, based on arrival time to the final destination, that shows the departure time for each intermediate stop where I must change transportation.

## Getting Started
### 1. Prerequisites
 - Git
 - Visual Studio Code
 - PlatformIO IDE
 - A Trafiklab account with the required API keys.

### 2. Clone the repository
`git clone https://github.com/Oka007/PA1484-Group-9.git`

Open the cloned repository in visual Studio Code.

### 3. Configure Secrets
Create a file named `secrets.h` and place it inside the `project/` directory.

```
static const char* WIFI_SSID = "YOUR_WIFI_SSID";

static const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

static const char* api_Key = "YOUR_TRAFIKLAB_API_KEY";

static const char* RESROBOT_API_KEY = "YOUR_RESROBOT_API_KEY";
```

API keys can be obtained from Trafiklab

### 4. Connect the device
Connect the LilyGO T4-S3 to your computer via the USB cable.

### 5. Upload the filesystem
The application uses LittleFS to store local station information, the station dataset is located at:
`data/karlskrona_stations.json`
Upload the filesystem before running the application for the first time, this only needs to be done once.

### 6. Build and upload
Build the application via the PlatformIO `build` button.
Upload the application to the connected ESP32 via the `upload` button. Make sure the ESP32 is in upload mode.

## Usage
The application consists of four main screens.

### Welcome screen
Displays project name, version and development team.

### Departure screen
Displays the selected station's departures. This is refreshed automatically every 60 seconds.

### Settings screen
The settings screen allows the user to:
 - Search for stations
 - Select a station 
 - Filter by bus, train or ferry
 - Manually refresh departure info
 - View Wi-Fi and API connection status

Selected settings are stored using preferences library. 

### Journey selection screen
Select a departure station and a destination to search for journey routes.

The application selects the journey with the earliest arrival time and displays the relevant travel information.

# Troubleshooting

## The screen still shows the old interface, and touch does nothing

The board is probably still in upload mode. Tap **RESET/RST once**. 
A retained image on the AMOLED does not mean the application is running.

## Upload cannot connect

1. Stop PlatformIO Monitor with `Ctrl+C`.
2. Disconnect and reconnect the USB cable if the port is locked.
3. Repeat the BOOT/RESET upload-mode sequence.
4. Start Upload again.

## The screen is black

Open PlatformIO Monitor after resetting. Startup errors are printed at 115200
baud and also stored as `/debug.log` on the device.

## Contributors
Developed by Group 9 as part of the PA1484 course at Blekinge Institute of technology.

Names:
 - Olle Andersson
 - Olof Carlander
 - Josefine Johnsson
 - Mahmmod Sulaiman
 - Saga Lindqvist (left the project early)

