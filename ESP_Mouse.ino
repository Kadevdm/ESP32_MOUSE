#include <Wire.h>
#include <MPU6050.h>
#include <HijelHID_BLEMouse.h>

// =========================
// DEVICES
// =========================

MPU6050 mpu;

HijelBLEMouse bleMouse("ESP32", "Kade", 100);

// =========================
// BUTTON PINS
// =========================

const int CALIBRATION_BUTTON = 17;
const int LEFT_BUTTON = 19;
const int RIGHT_BUTTON = 18;

const int CALIBRATION_LED = 2;

// BUTTON DEBOUNCE
const unsigned long DEBOUNCE_DELAY = 40;

// BUTTON STATES
bool lastCalibrationReading = HIGH;
bool lastLeftReading = HIGH;
bool lastRightReading = HIGH;

bool calibrationState = HIGH;
bool leftState = HIGH;
bool rightState = HIGH;

unsigned long calibrationTimer = 0;
unsigned long leftTimer = 0;
unsigned long rightTimer = 0;

// BUTTON EVENTS
bool calibrationPressed = false;
bool calibrationReleased = false;

bool leftPressed = false;
bool leftReleased = false;

bool rightPressed = false;
bool rightReleased = false;

// =========================
// CONFIGURATION
// =========================

// SENSITIVITY
const float SENS_X = 10;
const float SENS_Y = 15;
const float SENS_VAL = 0.0001;

// DEADZONE
const int DEADZONE = 150;

// CALIBRATION
const int CALIBRATION_SAMPLES = 1000;

// AXIS MAPPING
const bool INVERT_X = true;
const bool INVERT_Y = false;
const bool SWAP_AXES = true;

// ACCELERATION
const float ACCELERATION = 0.5;
const float MAX_ACCELERATION = 3.0;

// SCROLL SENSITIVITY
const float SCROLL_SENSITIVITY = 0.4;

// CALIBRATION OFFSETS
float offsetX = 0;
float offsetY = 0;

// SCROLL MODE
bool scrollMode = false;
float scrollAccumulator = 0;

// RECALIBRATION CONTROL
bool calibrationChordHandled = false;

// BLUETOOTH STATUS
bool previousConnectionState = false;
bool previousPairingState = false;

// =========================
// SETUP
// =========================

void setup() {

    Serial.begin(115200);

    // BUTTON INPUTS
    pinMode(CALIBRATION_BUTTON, INPUT_PULLUP);
    pinMode(LEFT_BUTTON, INPUT_PULLUP);
    pinMode(RIGHT_BUTTON, INPUT_PULLUP);

    // CALIBRATION LED
    pinMode(CALIBRATION_LED, OUTPUT);
    digitalWrite(CALIBRATION_LED, LOW);

    // INITIALISE MPU6050
    Wire.begin(21, 22);

    mpu.initialize();

    if (!mpu.testConnection()) {

        Serial.println("MPU6050 connection failed!");

        while (true) {
            delay(1000);
        }
    }

    Serial.println("MPU6050 detected!");

    // INITIAL CALIBRATION
    calibrateGyroscope();

    // START BLUETOOTH
    Serial.println("Starting Bluetooth...");

    // ENABLE BLUETOOTH DEBUG LOGGING
    bleMouse.setLogLevel(HIDLogLevel::Normal);

    bleMouse.begin();

    Serial.println("Bluetooth mouse started!");
    Serial.println("Pair with: ESP32");
}

// =========================
// CALIBRATION
// =========================

void calibrateGyroscope() {

    // TURN LED ON
    digitalWrite(CALIBRATION_LED, HIGH);

    Serial.println();
    Serial.println("PLACE DEVICE FLAT!");
    Serial.println("Calibrating in 3 seconds...");

    delay(3000);

    long totalX = 0;
    long totalY = 0;

    Serial.println("CALIBRATING");

    for (int i = 0; i < CALIBRATION_SAMPLES; i++) {

        int16_t ax, ay, az;
        int16_t gx, gy, gz;

        mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

        totalX += gx;
        totalY += gy;

        delay(10);
    }

    offsetX = (float)totalX / CALIBRATION_SAMPLES;
    offsetY = (float)totalY / CALIBRATION_SAMPLES;

    Serial.println("Calibration complete!");

    Serial.print("X Offset: ");
    Serial.println(offsetX);

    Serial.print("Y Offset: ");
    Serial.println(offsetY);

    // RESET SCROLL ACCUMULATOR
    scrollAccumulator = 0;

    // TURN LED OFF
    digitalWrite(CALIBRATION_LED, LOW);
}

// =========================
// BUTTON DEBOUNCING
// =========================

void updateButton(
    int pin,
    bool &lastReading,
    bool &stableState,
    unsigned long &timer,
    bool &pressed,
    bool &released
) {

    bool reading = digitalRead(pin);

    pressed = false;
    released = false;

    if (reading != lastReading) {

        timer = millis();
        lastReading = reading;
    }

    if ((millis() - timer) > DEBOUNCE_DELAY) {

        if (reading != stableState) {

            stableState = reading;

            if (stableState == LOW) {
                pressed = true;
            }
            else {
                released = true;
            }
        }
    }
}

// =========================
// BLUETOOTH STATUS
// =========================

void checkBluetoothStatus() {

    bool connected = bleMouse.isConnected();
    bool paired = bleMouse.isPaired();

    if (connected != previousConnectionState) {

        if (connected) {
            Serial.println("[BLE] Device connected!");
        }
        else {
            Serial.println("[BLE] Device disconnected!");
        }

        previousConnectionState = connected;
    }

    if (paired != previousPairingState) {

        if (paired) {
            Serial.println("[BLE] Pairing authenticated!");
        }
        else {
            Serial.println("[BLE] Pairing inactive!");
        }

        previousPairingState = paired;
    }
}

// =========================
// MAIN PROGRAM
// =========================

void loop() {

    // =========================
    // BLUETOOTH STATUS
    // =========================

    checkBluetoothStatus();

    // =========================
    // UPDATE BUTTON STATES
    // =========================

    updateButton(
        CALIBRATION_BUTTON,
        lastCalibrationReading,
        calibrationState,
        calibrationTimer,
        calibrationPressed,
        calibrationReleased
    );

    updateButton(
        LEFT_BUTTON,
        lastLeftReading,
        leftState,
        leftTimer,
        leftPressed,
        leftReleased
    );

    updateButton(
        RIGHT_BUTTON,
        lastRightReading,
        rightState,
        rightTimer,
        rightPressed,
        rightReleased
    );

    // =========================
    // THREE-BUTTON CALIBRATION
    // =========================

    if (
        calibrationState == LOW &&
        leftState == LOW &&
        rightState == LOW &&
        !calibrationChordHandled
    ) {

        calibrationChordHandled = true;

        Serial.println("[SYSTEM] Recalibration activated!");

        calibrateGyroscope();
    }

    // RESET CHORD AFTER ALL BUTTONS RELEASED
    if (
        calibrationState == HIGH &&
        leftState == HIGH &&
        rightState == HIGH
    ) {

        calibrationChordHandled = false;
    }

    // =========================
    // SCROLL MODE TOGGLE
    // =========================

    if (calibrationReleased && !calibrationChordHandled) {

        scrollMode = !scrollMode;

        scrollAccumulator = 0;

        if (scrollMode) {
            Serial.println("[MODE] SCROLL MODE ON");
        }
        else {
            Serial.println("[MODE] SCROLL MODE OFF");
        }
    }

    // =========================
    // BLUETOOTH CONNECTION
    // =========================

    if (!bleMouse.isPaired()) {

        delay(10);
        return;
    }

    // =========================
    // PREVENT CLICKS DURING CALIBRATION
    // =========================

    if (
        calibrationChordHandled ||
        (calibrationState == LOW &&
         leftState == LOW &&
         rightState == LOW)
    ) {

        delay(10);
        return;
    }

    // =========================
    // LEFT CLICK
    // =========================

    if (leftPressed && !calibrationChordHandled) {

        Serial.println("[MOUSE] Left click");

        bleMouse.click(MouseButton::Left, 25);
    }

    // =========================
    // RIGHT CLICK
    // =========================

    if (rightPressed && !calibrationChordHandled) {

        Serial.println("[MOUSE] Right click");

        bleMouse.click(MouseButton::Right, 25);
    }

    // =========================
    // READ GYROSCOPE
    // =========================

    int16_t ax, ay, az;
    int16_t gx, gy, gz;

    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

    // APPLY CALIBRATION
    float correctedX = gx - offsetX;
    float correctedY = gy - offsetY;

    // =========================
    // APPLY DEADZONE
    // =========================

    if (abs(correctedX) < DEADZONE) {
        correctedX = 0;
    }

    if (abs(correctedY) < DEADZONE) {
        correctedY = 0;
    }

    // =========================
    // CALCULATE ACCELERATION
    // =========================

    float speed = max(abs(correctedX), abs(correctedY));

    float acceleration =
        1 + (speed * ACCELERATION / 1000.0);

    acceleration = min(acceleration, MAX_ACCELERATION);

    // =========================
    // SCROLL MODE
    // =========================

    if (scrollMode) {

        float scrollMovement =
            correctedY *
            SENS_Y *
            SENS_VAL *
            acceleration *
            SCROLL_SENSITIVITY;

        scrollAccumulator += scrollMovement;

        int scrollAmount = (int)scrollAccumulator;

        if (scrollAmount != 0) {

            scrollAmount = constrain(scrollAmount, -127, 127);

            bleMouse.addScroll(scrollAmount);

            scrollAccumulator -= scrollAmount;
        }
    }

    // =========================
    // NORMAL MOUSE MODE
    // =========================

    else {

        float moveX = correctedX * SENS_X * SENS_VAL;
        float moveY = correctedY * SENS_Y * SENS_VAL;

        // APPLY ACCELERATION
        moveX *= acceleration;
        moveY *= acceleration;

        // SWAP AXES
        if (SWAP_AXES) {

            float temp = moveX;

            moveX = moveY;
            moveY = temp;
        }

        // INVERT DIRECTIONS
        if (INVERT_X) {
            moveX = -moveX;
        }

        if (INVERT_Y) {
            moveY = -moveY;
        }

        // CONVERT TO INTEGER
        int mouseX = (int)moveX;
        int mouseY = (int)moveY;

        // LIMIT MOVEMENT
        mouseX = constrain(mouseX, -127, 127);
        mouseY = constrain(mouseY, -127, 127);

        // SEND BLUETOOTH MOVEMENT
        if (mouseX != 0 || mouseY != 0) {

            bleMouse.move(mouseX, mouseY);
        }
    }

    delay(10);
}