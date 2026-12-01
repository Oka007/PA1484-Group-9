

#include "journeySelectionScreen.h"
#include "settingsScreen.h"
#include "Arduino.h"
#include "api.h"

String readStations();

static lv_obj_t* fromStop;
static lv_obj_t* toStop;
static lv_obj_t* from_search;
static lv_obj_t* to_search;
static lv_obj_t* resultLabel;
LV_FONT_DECLARE(Swedish);


//gets the id:s of the stops
static String get_stop_id_by_name(String name){
    for(JsonObject station : station_array){
        if(station["StopLocation"]["name"].as<String>() == name){
            return station["StopLocation"]["extId"].as<String>();
        }
    } 
    return "";
}

static void getSelectedStops(lv_event_t*)
{
    //declares
    char  fromBuf[64];
    char  toBuf[64]; 

    
    lv_dropdown_get_selected_str(fromStop, fromBuf, sizeof(fromBuf));
    lv_dropdown_get_selected_str(toStop, toBuf, sizeof(toBuf));

    String from_name = String(fromBuf);
    String to_name = String(toBuf);

    if (from_name == to_name || from_name == "no results" || to_name == "no results") return;

    String fromId = get_stop_id_by_name(from_name);
    String toId = get_stop_id_by_name(to_name);

    if(fromId.isEmpty() || toId.isEmpty()) return;


    JsonDocument journeys = getJourneys(fromId, toId);

    JsonObject bestTrip;
    String bestArrival = "";

// get the hole trip if there no changes //
    for (JsonObject trip : journeys["Trip"].as<JsonArray>()) {

        String date = trip["Destination"]["date"].as<String>();
        String time = trip["Destination"]["time"].as<String>();


        if (date.isEmpty() || time.isEmpty()) continue;

        String arrival = date + time;

        if (bestArrival == "" || arrival.compareTo(bestArrival) < 0) {
            bestArrival = arrival;
            bestTrip = trip;
        }
    }

    if (bestTrip.isNull()) {
        lv_label_set_text(resultLabel, "No Trip found");
        return;
    }

    String result = "Best Journey\n";
    int ride = 0;

// get and  Journeys parts from API //
    for (JsonObject part : bestTrip["LegList"]["Leg"].as<JsonArray>()) {

        if (part["type"].as<String>() != "JNY") continue;

        String start = part["Origin"]["name"].as<String>();
        String time = part["Origin"]["time"].as<String>();
        String vehicle = part["name"].as<String>();

        if (ride == 0) {
            result += "Start: ";
        } else {
            result += "Change: ";
        }

        result += time + " " + start + " - " + vehicle + "\n";
        ride++;
    }

    if (ride == 1) result += "No changes\n";

    result += "Arrival: ";
    result += bestTrip["Destination"]["time"].as<String>();

    lv_label_set_text(resultLabel, result.c_str());
}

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

        lv_dropdown_set_options(fromStop, matches.c_str());
    }
}

//Makes an event everytime a key on the keyboard gets pressed
static void event_keyboard2(lv_event_t*e){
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

        lv_dropdown_set_options(toStop, matches.c_str());
    }
}
// create the journeyscreen  //
void create_journey_selection_screen(lv_obj_t* journeyTile)
{
    lv_obj_t* title = lv_label_create(journeyTile);
    lv_label_set_text(title, "Journey Selection");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    String stations = readStations();

    lv_obj_t* fromLabel = lv_label_create(journeyTile);
    lv_label_set_text(fromLabel, "From");
    lv_obj_align(fromLabel, LV_ALIGN_TOP_LEFT, 20, 140);

    fromStop = lv_dropdown_create(journeyTile);
    lv_dropdown_set_options(fromStop, stations.c_str());
    lv_obj_set_width(fromStop, 250);
    lv_obj_align(fromStop, LV_ALIGN_TOP_LEFT, 20, 160);
    lv_obj_set_style_text_font(fromStop, &Swedish, LV_PART_MAIN);

    lv_obj_t *fromStop_items = lv_dropdown_get_list(fromStop);
    lv_obj_set_style_text_font(fromStop_items, &Swedish, LV_PART_MAIN);
    lv_obj_set_style_text_font(fromStop_items, &Swedish, LV_PART_SELECTED);

    lv_obj_t* toLabel = lv_label_create(journeyTile);
    lv_label_set_text(toLabel, "To");
    lv_obj_align(toLabel, LV_ALIGN_TOP_RIGHT, -20, 140);

    toStop = lv_dropdown_create(journeyTile);
    lv_dropdown_set_options(toStop, stations.c_str());
    lv_obj_set_width(toStop, 250);
    lv_obj_align(toStop, LV_ALIGN_TOP_RIGHT, -20, 160);
    lv_obj_set_style_text_font(toStop, &Swedish, LV_PART_MAIN);

    lv_obj_t *toStop_items = lv_dropdown_get_list(toStop);
    lv_obj_set_style_text_font(toStop_items, &Swedish, LV_PART_MAIN);
    lv_obj_set_style_text_font(toStop_items, &Swedish, LV_PART_SELECTED);

    lv_obj_t* resultBox = lv_obj_create(journeyTile);
    lv_obj_set_size(resultBox, 300, 130);
    lv_obj_align(resultBox, LV_ALIGN_CENTER, 0, 50);
    lv_obj_set_scroll_dir(resultBox, LV_DIR_VER);
    lv_obj_set_style_text_font(resultBox, &Swedish, LV_PART_MAIN);

    resultLabel = lv_label_create(resultBox);
    lv_obj_set_width(resultLabel, lv_pct(100));
    lv_label_set_long_mode(resultLabel, LV_LABEL_LONG_WRAP);
    lv_label_set_text(resultLabel, "No journeys yet");


    lv_obj_add_event_cb(fromStop, getSelectedStops, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(toStop, getSelectedStops, LV_EVENT_VALUE_CHANGED, NULL);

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
    lv_obj_t * kb = lv_keyboard_create(journeyTile);

    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_1, kb_map, kb_ctrl);
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_1);
    lv_obj_set_style_text_font(kb, &Swedish, LV_PART_MAIN);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);

    //Create a text area (ta) The keyboard will write here
    lv_obj_t * ta = lv_textarea_create(journeyTile);
    lv_obj_align(ta, LV_ALIGN_TOP_LEFT, 0, 60);
    lv_obj_set_size(ta, lv_pct(45), 80);
    lv_obj_set_style_text_font(ta, &Swedish, LV_PART_MAIN);

    lv_obj_t * ta2 = lv_textarea_create(journeyTile);
    lv_obj_align(ta2, LV_ALIGN_TOP_RIGHT, 0, 60);
    lv_obj_set_size(ta2, lv_pct(45), 80);
    lv_obj_set_style_text_font(ta2, &Swedish, LV_PART_MAIN);

    //makes something happen when you click or write something
    lv_obj_add_event_cb(ta2, event_keyboard2, LV_EVENT_ALL, kb);
    lv_obj_add_event_cb(ta, event_keyboard, LV_EVENT_ALL, kb);
    lv_obj_add_event_cb(journeyTile, clicked_outside, LV_EVENT_CLICKED, kb);
}

