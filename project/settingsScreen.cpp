#include "settingsScreen.h"
// #include "project.ino"
#include "secrets.h"
#include "saveSettings.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "departureScreen.h"
#include "api.h"
#include <string.h>
#include <ctype.h>

lv_obj_t *wifiStatus = nullptr;
lv_obj_t *apiStatus = nullptr;
lv_obj_t *stop_list;

static JsonDocument station_json;
JsonArray station_array;

//Global variable that shows what station is selected 
String station_alt = "";

std::string selected_stop_id = "";

std::string selected_transport = "ALL";

LV_FONT_DECLARE(Swedish);

//Makes every letter lowercase
static String to_swedish_lower(String str){
    str.replace("Ä", "ä");
    str.replace("Ö", "ö");
    str.replace("Å", "å");
    str.toLowerCase();
    return str;
}

//filters stations based on if their names contain certain letters
static String filterstations(const char* search){
    String filterd_options = "";
    String search_text = to_swedish_lower(String(search));

    search_text.toLowerCase();

    for(JsonObject station : station_array){
        String name = station["StopLocation"]["name"].as<String>();
        String name_lower = name;
        name_lower = to_swedish_lower(name);

        if(search_text.length() == 0 || name_lower.indexOf(search_text) != -1){
            if(filterd_options.length() > 0){
                filterd_options += "\n";
            }
            filterd_options += name;
        }
    }
    if(filterd_options.length() == 0){
        return "no results";
    }
    return filterd_options;
}

String readStations() {
    Serial.println("Run readStations()");

    if (!LittleFS.begin(true)) {
        Serial.println("Could not begin LittleFS");
        return "";
    }

    File file = LittleFS.open("/karlskrona_stations.json", "r");

    if (!file) {
        Serial.println("Stations could not be opened");
        return "";
    }


    DeserializationError error = deserializeJson(station_json, file);
    file.close();

    if(error){
        Serial.print("Deserialisation failed: ");
        Serial.println(error.f_str());
        return "";
    }

    station_array = station_json["stopLocationOrCoordLocation"].as<JsonArray>();
    
    String station_options = "";

    for (JsonObject station : station_array) {
        String name = station["StopLocation"]["name"];

        if (station_options.length() > 0) {
            station_options += "\n";
        }

        station_options += name;
    }

    return station_options;
}

// Makes an event based on what changes with the stations drop box
static void event_handler_stops(lv_event_t *e)
{
    // Changes the former station to the one selected
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if (code == LV_EVENT_VALUE_CHANGED)
    {
        char buf[64];
        lv_dropdown_get_selected_str(obj, buf, sizeof(buf));
        LV_LOG_USER("Option: %s", buf);

        //Ignore when to user is klicking on the error message when there is no results
        if (strcmp(buf, "no results") == 0) {
            return;
        }

        //Changes the station that is chosen 
        station_alt = String(buf);

        int selectedVal = 0;

        for(int i = 0; i < station_array.size(); ++i){
            if(station_array[i]["StopLocation"]["name"].as<String>() == station_alt){
                selectedVal = i;
                break;
            }
        }

        // Change stored setting
        preferences.putInt("selectedStop", selectedVal);
        Serial.println("STOP");

        // Update departure screen
        update_departure_title(selectedVal);
        selected_stop_id = station_array[selectedVal]["StopLocation"]["extId"].as<std::string>();
        JsonDocument api_json;
        api_json = getApiData(selected_stop_id);
        departures = readDepartures(api_json);
        update_departure_screen(departures, selected_transport);
    }
}
// Makes an event based on what changes with the transporttypes drop box
static void event_handler_transport(lv_event_t *e)
{
    // Changes the former tranporttype to the one selected
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);
    if (code == LV_EVENT_VALUE_CHANGED)
    {
        char buf[32];
        lv_dropdown_get_selected_str(obj, buf, sizeof(buf));
        LV_LOG_USER("Option: %s", buf);

        // Change stored setting
        int selectedVal = lv_dropdown_get_selected(obj);
        preferences.putInt("selectedTran", selectedVal);
        Serial.println("TRANSPORT");

        // Update to selected transport type
        selected_transport = buf;

        // Update departure screen
        selected_stop_id = station_array[selectedVal]["StopLocation"]["extId"].as<std::string>();
        JsonDocument api_json;
        api_json = getApiData(selected_stop_id);
        departures = readDepartures(api_json);
        update_departure_screen(departures, selected_transport);
    }
}
//Funktion that makes a keyboard go away when you click outside said keyboard
static void clicked_outside(lv_event_t * e){
    lv_obj_t * kb = (lv_obj_t *)lv_event_get_user_data(e);

    lv_obj_t * ta = lv_keyboard_get_textarea(kb);
    if(ta != NULL){
        lv_obj_clear_state(ta, LV_STATE_FOCUSED);
    }
    //hides keyboard
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
}

//Makes an event everytime a key on the keyboard gets pressed
static void event_keyboard(lv_event_t*e){
    //Gets the type of event is happening
    lv_event_code_t code = lv_event_get_code(e);

    lv_obj_t * ta = lv_event_get_target(e);
    lv_obj_t * kb = (lv_obj_t *)lv_event_get_user_data(e);

    //Makes the keyboard apear every time you click on the text box
    if(code == LV_EVENT_CLICKED || code == LV_EVENT_FOCUSED){
        lv_keyboard_set_textarea(kb, ta);
        lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
    }
    //If you click on the check mark or outside the keyboard then you the keyboard will disapear
    else if(code == LV_EVENT_READY || code == LV_EVENT_DEFOCUSED){
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_state(ta, LV_STATE_FOCUSED);
    }
    if(code == LV_EVENT_CANCEL){
        lv_textarea_set_text(ta, "");
    }
    if(code == LV_EVENT_VALUE_CHANGED){
        const char * txt = lv_textarea_get_text(ta);
        String matches = filterstations(txt);

        lv_dropdown_set_options(stop_list, matches.c_str());
    }
}

static void refresh_departures(lv_event_t* event)
// Refreshbuttons actions while being pressed.
{
    refresh_departures();
}

// Create the settings screen UI
void create_settings_screen(lv_obj_t *settingsTile)
{
    lv_obj_t *title = lv_label_create(settingsTile);
    lv_obj_add_flag(settingsTile, LV_OBJ_FLAG_CLICKABLE);

    lv_label_set_text(title, "settings");

    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // Connection status area
    wifiStatus = lv_label_create(settingsTile);
    apiStatus = lv_label_create(settingsTile);

    lv_label_set_text(wifiStatus, "WiFi Connection: 0%");
    lv_obj_align(wifiStatus, LV_ALIGN_TOP_RIGHT, -5, 5);
    lv_label_set_text(apiStatus, "API not connected");
    lv_obj_align(apiStatus, LV_ALIGN_TOP_LEFT, 5, 5);
    

    // Create a drop down list for stations
    stop_list = lv_dropdown_create(settingsTile);
    lv_dropdown_set_options(stop_list, readStations().c_str());
    lv_obj_set_style_text_font(stop_list, &Swedish, LV_PART_MAIN);

    lv_obj_t *stop_list_items = lv_dropdown_get_list(stop_list);
    lv_obj_set_style_text_font(stop_list_items, &Swedish, LV_PART_MAIN);
    lv_obj_set_style_text_font(stop_list_items, &Swedish, LV_PART_SELECTED);
    
    // Set selected stop to saved settings during startup
    int selectedStop = preferences.getInt("selectedStop");
    lv_dropdown_set_selected(stop_list, selectedStop);

    // Set the size and position of drop down list for stations
    lv_obj_set_size(stop_list, 250, 100);
    lv_obj_align(stop_list, LV_ALIGN_TOP_LEFT, 20, 160);

    // Makes an event happen every time a change happens in the list for stations
    lv_obj_add_event_cb(stop_list, event_handler_stops, LV_EVENT_ALL, NULL);

    // Create a drop down list for transport types
    lv_obj_t *trans_list = lv_dropdown_create(settingsTile);
    lv_dropdown_set_options(trans_list, "ALL\nBUS\nTRAIN\nFERRY");
    lv_obj_set_style_text_font(trans_list, &lv_font_montserrat_18, LV_PART_MAIN);

    lv_obj_t *trans_list_items = lv_dropdown_get_list(stop_list);
    lv_obj_set_style_text_font(trans_list_items, &Swedish, LV_PART_MAIN);
    lv_obj_set_style_text_font(trans_list_items, &Swedish, LV_PART_SELECTED);
    
    // Set selected tranport-type to saved settings during startup
    int selected_trans = preferences.getInt("selectedTran");
    lv_dropdown_set_selected(trans_list, selected_trans);

    // Set the size and position of drop down list for transport-type
    lv_obj_set_size(trans_list, 250, 100);
    lv_obj_align(trans_list, LV_ALIGN_TOP_RIGHT, -20, 160);

    // Makes an event happen every time a change happens in the list for tranport-types
    lv_obj_add_event_cb(trans_list, event_handler_transport, LV_EVENT_ALL, NULL);

    // Creates button
    lv_obj_t* refreshButton = lv_btn_create(settingsTile);

    //  Aligns button
    lv_obj_set_size(refreshButton, 110, 40);
    lv_obj_align(refreshButton, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // Adds a click event to button
    lv_obj_add_event_cb(refreshButton, refresh_departures, LV_EVENT_CLICKED, NULL);

    // Adds a button label
    lv_obj_t* refreshLabel = lv_label_create(refreshButton);
    lv_label_set_text(refreshLabel, "Refresh");
    lv_obj_center(refreshLabel);
    
    //Create keyboard map
    static const char * kb_map[] = {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "Å", LV_SYMBOL_BACKSPACE, "\n",
                                    "A", "S", "D", "F", "G", "H", "J", "K", "L", "Ö", "Ä",  LV_SYMBOL_NEW_LINE, "\n",
                                    "Z", "X", "C", "V", "B", "N", "M", ".", "\n",
                                    LV_SYMBOL_CLOSE, " ",  " ", " ", LV_SYMBOL_OK, NULL
                                   };

    //Set the relative width of the buttons and other controls
    static const lv_btnmatrix_ctrl_t kb_ctrl[] = {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 6,
                                                     4, 4, 4, 4, 4, 4, 4, 4, 4, 6,
                                                     4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
                                                     2, LV_BTNMATRIX_CTRL_HIDDEN | 2, 6, LV_BTNMATRIX_CTRL_HIDDEN | 2, 2
                                                    };

    //Create a keyboard and add the new map as USER_1 mode
    lv_obj_t * kb = lv_keyboard_create(settingsTile);

    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_1, kb_map, kb_ctrl);
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_1);
    lv_obj_set_style_text_font(kb, &Swedish, LV_PART_MAIN);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);

    //Create a text area (ta) The keyboard will write here
    lv_obj_t * ta = lv_textarea_create(settingsTile);
    lv_obj_align(ta, LV_ALIGN_TOP_MID, 0, 60);
    lv_obj_set_size(ta, lv_pct(90), 80);
    lv_obj_set_style_text_font(ta, &Swedish, LV_PART_MAIN);

    //makes something happen when you click or write something
    lv_obj_add_event_cb(ta, event_keyboard, LV_EVENT_ALL, kb);
    lv_obj_add_event_cb(settingsTile, clicked_outside, LV_EVENT_CLICKED, kb);
}

