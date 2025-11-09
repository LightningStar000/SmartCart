// =========================================================
// SMART SHOPPING CART NAVIGATOR SKETCH (MULTI-LEVEL MENU)
// Arduino Uno R3 Hackathon Project (16x2 LCD, 2 Buttons, Potentiometer)
// =========================================================

// --- 1. LIBRARIES ---
#include <LiquidCrystal.h> 
#include <string.h> 

// --- 2. HARDWARE DEFINITIONS ---
// LCD Pins (unchanged from parallel setup)
const int rs = 12, en = 11, d4 = 5, d5 = 4, d6 = 3, d7 = 7; 
LiquidCrystal lcd(rs, en, d4, d5, d6, d7); 

// Input Pins (NEW: Added a second button on D8)
const int POT_PIN = A0;      // Potentiometer for Menu Scroll
const int SELECT_BUTTON_PIN = 2; // Button for Selecting (D2)
const int BACK_BUTTON_PIN = 8;   // Button for Going Back (D8)

// --- 3. DATA STRUCTURE (The Categorized Database) ---

// Base struct for item details
struct ItemData {
  const char* name;
  bool available;
  const char* loc; // Location (previously 'Loc xx' or 'STF')
};

// Define the lists of items for each category
const ItemData PRODUCE[] = { 
  {"Apples (Red)", true, "Sec A"}, 
  {"Lettuce", false, "Sec A"}, 
  {"Carrots (Bag)", true, "Sec B"} 
};
            
const ItemData MEAT[] = { 
  {"Chicken Breast", true, "Deli 1"}, 
  {"Ground Beef", true, "Deli 2"},
  {"Pork Ribs", false, "Deli 3"} 
};

const ItemData SNACKS[] = { 
  {"Chips (Salt)", true, "Loc 12"}, 
  {"Cookies (Choc)", true, "Loc 12"}, 
  {"Soda (Diet)", true, "Loc 13"} 
};

// NEW: Dairy Category
const ItemData DAIRY[] = { 
  {"Eggs (12)", true, "Ref 1"}, 
  {"Milk (Gal)", true, "Ref 2"}, 
  {"Yogurt (Greek)", false, "Ref 3"} // Example of an unavailable item
};


// Define the Category structure (points to its item list)
struct Category {
  const char* name;
  const ItemData* items; // Pointer to the item array
  int num_items;         // Number of items in that array
};

const Category CATEGORIES[] = {
  {"PRODUCE", PRODUCE, 3},
  {"MEAT", MEAT, 3},
  {"SNACKS", SNACKS, 3},
  {"DAIRY", DAIRY, 3} // Added Dairy
};
const int NUM_CATEGORIES = 4; // Updated to reflect the new category count

// --- 4. STATE MANAGEMENT ---
enum AppState {
  STATE_CATEGORY_MENU,  // Selecting a top-level category (NEW Start State)
  STATE_ITEM_MENU,      // Selecting an item within a category
  STATE_RESULT          // Viewing item details
};

// Set the default/initial state to the Category Menu
AppState currentState = STATE_CATEGORY_MENU;

// --- 5. GLOBAL STATE VARIABLES ---
// currentMenuIndex is used for scrolling in both Category and Item menus.
int currentMenuIndex = 0; 
int selectedCategoryIndex = 0; 
int selectedItemIndex = 0;

unsigned long buttonSelectPressTime = 0;
unsigned long buttonBackPressTime = 0;
const long DEBOUNCE_DELAY = 50; 

// =========================================================
// FUNCTION PROTOTYPES
// =========================================================
void displayResult(int categoryIndex, int itemIndex);
void handleStateChange(AppState newState);
void handleCategoryMenuState(bool selectPressed, bool backPressed);
void handleItemMenuState(bool selectPressed, bool backPressed);
void handleResultState(bool backPressed);

// =========================================================
// SETUP FUNCTION (Runs once on startup)
// =========================================================
void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2); 
  
  // Setup both button pins with internal pull-up resistors
  pinMode(SELECT_BUTTON_PIN, INPUT_PULLUP);
  pinMode(BACK_BUTTON_PIN, INPUT_PULLUP);
  
  // Start directly on the Category Menu screen
  handleStateChange(STATE_CATEGORY_MENU);
}

// =========================================================
// LOOP FUNCTION (Runs repeatedly)
// =========================================================
void loop() {
  // --- 1. Debounce and Read Buttons ---
  bool selectPressed = false;
  bool backPressed = false;

  // Read Select Button
  if (digitalRead(SELECT_BUTTON_PIN) == LOW) {
    if (millis() - buttonSelectPressTime > DEBOUNCE_DELAY) {
      selectPressed = true;
      buttonSelectPressTime = millis();
    }
  }

  // Read Back Button
  if (digitalRead(BACK_BUTTON_PIN) == LOW) {
    if (millis() - buttonBackPressTime > DEBOUNCE_DELAY) {
      backPressed = true;
      buttonBackPressTime = millis();
    }
  }

  // --- 2. State Machine Logic ---
  if (currentState == STATE_CATEGORY_MENU) {
    handleCategoryMenuState(selectPressed, backPressed);
  } else if (currentState == STATE_ITEM_MENU) {
    handleItemMenuState(selectPressed, backPressed);
  } else if (currentState == STATE_RESULT) {
    handleResultState(backPressed);
  }
}

// =========================================================
// STATE HANDLERS
// =========================================================

void handleStateChange(AppState newState) {
  currentState = newState;
  currentMenuIndex = 0; // Reset scroll index when changing menus
  lcd.clear();
  
  // CRITICAL FIX: Aggressively reset button timers here. 
  // This prevents the button state from carrying over into the new state's loop iteration, 
  // which was causing the automatic double-selection.
  buttonSelectPressTime = millis(); 
  buttonBackPressTime = millis();

  // Force a display update on new menu screens
  if (currentState == STATE_CATEGORY_MENU) {
    currentMenuIndex = -1; // This guarantees display refresh in the next loop
    Serial.println("Starting Category Menu.");
  } else if (currentState == STATE_ITEM_MENU) {
    currentMenuIndex = -1;
    Serial.println("Starting Item Menu.");
  }
}

void handleCategoryMenuState(bool selectPressed, bool backPressed) {
  // --- 1. Handle Scrolling ---
  int potValue = analogRead(POT_PIN);
  int newIndex = constrain(
    map(potValue, 0, 1023, 0, NUM_CATEGORIES), 
    0, 
    NUM_CATEGORIES - 1
  );

  if (newIndex != currentMenuIndex) {
    currentMenuIndex = newIndex;
    
    // Refresh display
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("CATEGORIES:");
    
    lcd.setCursor(0, 1);
    lcd.print(">");
    // Print the category name
    for (int i = 0; i < 15 && CATEGORIES[currentMenuIndex].name[i] != '\0'; i++) {
        lcd.print(CATEGORIES[currentMenuIndex].name[i]);
    }
    Serial.print("Category Menu: ");
    Serial.println(CATEGORIES[currentMenuIndex].name);
  }

  // --- 2. Handle Navigation ---
  if (selectPressed) {
    selectedCategoryIndex = currentMenuIndex;
    handleStateChange(STATE_ITEM_MENU);
    // CRITICAL FIX: Return immediately after state change to prevent cascading actions
    return; 
  }
  
  if (backPressed) {
    // CATEGORY MENU is the top level, so the Back button does nothing here.
    Serial.println("Back button pressed. Ignored at top level.");
  }
}

void handleItemMenuState(bool selectPressed, bool backPressed) {
  const Category& currentCategory = CATEGORIES[selectedCategoryIndex];
  
  // --- 1. Handle Scrolling ---
  int potValue = analogRead(POT_PIN);
  int newIndex = constrain(
    map(potValue, 0, 1023, 0, currentCategory.num_items), 
    0, 
    currentCategory.num_items - 1
  );

  if (newIndex != currentMenuIndex) {
    currentMenuIndex = newIndex;
    
    // Refresh display
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(currentCategory.name); // Display the category name
    
    lcd.setCursor(0, 1);
    lcd.print(">");
    // Print the item name, truncating if necessary
    for (int i = 0; i < 15 && currentCategory.items[currentMenuIndex].name[i] != '\0'; i++) {
        lcd.print(currentCategory.items[currentMenuIndex].name[i]);
    }
    Serial.print("Item Menu: ");
    Serial.println(currentCategory.items[currentMenuIndex].name);
  }

  // --- 2. Handle Navigation ---
  if (selectPressed) {
    selectedItemIndex = currentMenuIndex;
    handleStateChange(STATE_RESULT);
    // CRITICAL FIX: Return immediately after state change to prevent cascading actions
    return;
  }
  
  if (backPressed) {
    // Go back to the Category selection menu
    handleStateChange(STATE_CATEGORY_MENU);
    // CRITICAL FIX: Return immediately after state change to prevent cascading actions
    return;
  }
}

void handleResultState(bool backPressed) {
  // The result screen is displayed once upon entering STATE_RESULT. 
  // We only need to handle the back action here.
  
  if (backPressed) {
    // Go back to the Item selection menu for the current category
    handleStateChange(STATE_ITEM_MENU);
    // CRITICAL FIX: Return immediately after state change to prevent cascading actions
    return;
  }
  
  // If no action, just redisplay the result
  displayResult(selectedCategoryIndex, selectedItemIndex);
}

// =========================================================
// DISPLAY LOGIC
// =========================================================

void displayResult(int categoryIndex, int itemIndex) {
  const ItemData& selectedItem = CATEGORIES[categoryIndex].items[itemIndex];

  // LINE 0: Display the selected item name (centered and truncated if needed)
  lcd.setCursor(0, 0);
  int len = strlen(selectedItem.name);
  int printLen = min(len, 16); 
  int startPos = (16 - printLen) / 2;
  lcd.setCursor(startPos, 0);
  
  for (int i = 0; i < printLen; i++) {
      lcd.print(selectedItem.name[i]);
  }

  // LINE 1: Display the status (Availability and Location/Note)
  lcd.setCursor(0, 1);
  if (selectedItem.available) {
    // If available: "Avail: YES [Loc xx]"
    lcd.print("Avail:YES");
    
    // Location goes to the right side (10-15)
    lcd.setCursor(10, 1);
    // Print the location code, ensuring it doesn't run past column 15
    for (int i = 0; i < 6 && selectedItem.loc[i] != '\0'; i++) {
        lcd.print(selectedItem.loc[i]);
    }

  } else {
   // Not available
    lcd.print("Avail: NOT Avail");
    
  }
  
  Serial.print("RESULT: ");
  Serial.println(selectedItem.name);
}