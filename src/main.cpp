#include <Arduino.h>

#define RELAY_CONTROL_PIN 5
#define RELAY_FEEDBACK_PIN 18
#define MEASUREMENTS_COUNT 10
#define CYCLE_PAUSE_MS 2000
#define RELAY_ACTIVE_LOW true   

volatile bool feedbackTriggered = false;
volatile uint32_t feedbackTimeUs = 0;

uint32_t commandTimeUs = 0;
uint32_t stateStartMs = 0;

uint32_t measurements[MEASUREMENTS_COUNT];
int measurementIndex = 0;

bool waitingForFeedback = false;
bool finished = false;

void IRAM_ATTR feedback_isr() {
    feedbackTimeUs = micros();
    feedbackTriggered = true;
}

void relayOn() {
    digitalWrite(RELAY_CONTROL_PIN, RELAY_ACTIVE_LOW ? LOW : HIGH);
}

void relayOff() {
    digitalWrite(RELAY_CONTROL_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW);
}

void setup() {
    Serial.begin(115200);
    delay(300);

    pinMode(RELAY_CONTROL_PIN, OUTPUT);
    relayOff();

    pinMode(RELAY_FEEDBACK_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(RELAY_FEEDBACK_PIN), feedback_isr, FALLING);

    Serial.println("Измерение времени срабатывания реле. 10 циклов.");
    stateStartMs = millis();
}

void printAverage() {
    uint32_t sum = 0;
    for (int i = 0; i < MEASUREMENTS_COUNT; i++) {
        sum += measurements[i];
    }
    float avg = (float)sum / MEASUREMENTS_COUNT;

    Serial.print("Среднее время срабатывания: ");
    Serial.print(avg, 1);
    Serial.println(" мкс");
}

void loop() {
    if (finished) {
        return;
    }

    uint32_t now = millis();

    if (!waitingForFeedback) {
       
        if (now - stateStartMs >= CYCLE_PAUSE_MS) {
            feedbackTriggered = false;
            commandTimeUs = micros();
            relayOn();
            waitingForFeedback = true;
        }
        return;
    }

    if (feedbackTriggered) {
        uint32_t delta = feedbackTimeUs - commandTimeUs;

        measurements[measurementIndex] = delta;
        measurementIndex++;

        Serial.print("Измерение ");
        Serial.print(measurementIndex);
        Serial.print(": ");
        Serial.print(delta);
        Serial.println(" мкс");

        relayOff();
        waitingForFeedback = false;
        stateStartMs = now;

        if (measurementIndex >= MEASUREMENTS_COUNT) {
            printAverage();
            finished = true;
        }
    }
}