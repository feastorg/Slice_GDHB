// Slice_GDHB: a sketch for the bench, for steps 10 to 15 of docs/testing.md.
//
// Serial, 115200 baud, single characters:
//   f, r     bridge on, at 0 %: forward (MOTOR+ is plus) or reverse. Only from off or 0 %
//   0, 2, 5  ramp to 0, 25 or 50 %; only after f or r
//   x        all four inputs of the bridge LOW, at any time: the motor coasts
//   HANG     hangs the sketch, to test the watchdog
// Every second, and after each of these, it prints the pins, what the motor gets, and STOP
// or FAULT:
//   D2=1 A0=1 A1=1 D6=0 D9=75% D11=1 motor=-25%
#include <Arduino.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

static const uint8_t ESTOP_PIN = 2;
static const uint8_t BLO = 6;        // leg B, MOTOR-, low side
static const uint8_t AHI = 9;        // leg A, MOTOR+, high side: OC1A
static const uint8_t ALO = 10;       // leg A, low side: OC1B
static const uint8_t BHI = 11;       // leg B, high side
static const uint8_t FAULT = A0;     // LOW = fault
static const uint8_t DRIVER_ON = A1; // RESET of the A4957. Never LOW again: that lets the gates go

static const int TOP = 400; // Timer1 up and down at 16 MHz: 20 kHz
static const unsigned long RAMP_US = 5000000UL / TOP; // per count: 5 s for the full range
static const unsigned long PRINT_MS = 1000;
static const unsigned long RX_IDLE_MS = 100;

static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLed statusLed;
static volatile bool stopEdge = false, faultEdge = false; // since the last pass
static int8_t direction = 0;     // 1 forward, -1 reverse, 0 off
static int duty = 0, target = 0; // what the motor gets, in counts of TOP

// Takes D9 and D10 from Timer1, which leaves them LOW, and sets the other two LOW. A LOW
// only ever switches a FET off, so the order does not matter. Also from the interrupts.
static void inputsLow()
{
    TCCR1A = _BV(WGM11);
    digitalWrite(BHI, LOW);
    digitalWrite(BLO, LOW);
}

static void off()
{
    inputsLow();
    direction = 0;
    duty = target = 0;
}

static void onStopChange()
{
    stopEdge = true;
    inputsLow();
}

// The next edge of the PWM can clear a latched fault in the A4957, so loop() could miss it.
// The LOW can be over before this runs: every change of A0 means that there was one.
ISR(PCINT1_vect)
{
    faultEdge = true;
    inputsLow();
}

// In reverse BHI holds MOTOR- at plus, so the motor gets the time in which D9 is LOW.
static void writeDuty()
{
    const int d9 = direction < 0 ? TOP - duty : duty;
    noInterrupts();
    OCR1A = d9;
    OCR1B = d9;
    interrupts();
}

// Both high sides on, or both low sides: 0 V across the motor.
static void start(int8_t to)
{
    off();
    direction = to;
    writeDuty();
    noInterrupts();
    if (!stopEdge && !faultEdge)
        TCCR1A = _BV(COM1A1) | _BV(COM1B1) | _BV(COM1B0) | _BV(WGM11); // D10 is D9 inverted
    interrupts();
    // Timer1 takes the new duty at its next TOP, and until then its outputs are what they
    // were. With leg B on that could be full speed, so leg B waits two periods.
    // At the first r the motor still gets a pulse forward, some 10 to 20 us (estimated from
    // the sheet). It is the A4957's own: with Q1 on it charges C8 through Q4.
    delayMicroseconds(100);
    noInterrupts();
    if (!stopEdge && !faultEdge)
        digitalWrite(to > 0 ? BLO : BHI, HIGH);
    interrupts();
}

static void ramp()
{
    static unsigned long last = 0;
    const unsigned long now = micros();
    if (duty == target)
        last = now;
    else if (now - last >= RAMP_US)
    {
        last += RAMP_US;
        duty += duty < target ? 1 : -1;
        writeDuty();
    }
}

static void command(char c, bool &fault)
{
    static uint8_t hang = 0;
    hang = c == "HANG"[hang] ? hang + 1 : c == 'H';
    if (hang == 4)
        for (;;)
        {
        }
    switch (c)
    {
    case 'f':
    case 'r':
    {
        const int8_t to = c == 'f' ? 1 : -1;
        if (duty == 0 && target == 0 && direction != to)
        {
            fault = false;
            start(to);
        }
        break;
    }
    case '0':
        target = 0;
        break;
    case '2':
        if (direction)
            target = TOP / 4;
        break;
    case '5':
        if (direction)
            target = TOP / 2;
        break;
    case 'x':
        off();
        break;
    }
}

// At most 60 characters: they fit the empty transmit buffer, so printing never waits.
static void printState(bool stopped, bool fault)
{
    Serial.print(F("D2="));
    Serial.print(digitalRead(ESTOP_PIN));
    Serial.print(F(" A0="));
    Serial.print(digitalRead(FAULT));
    Serial.print(F(" A1="));
    Serial.print(digitalRead(DRIVER_ON));
    Serial.print(F(" D6="));
    Serial.print(digitalRead(BLO));
    Serial.print(F(" D9="));
    Serial.print(TCCR1A & _BV(COM1A1) ? (int)(OCR1A * 100L / TOP) : 0);
    Serial.print(F("% D11="));
    Serial.print(digitalRead(BHI));
    Serial.print(F(" motor="));
    if (direction)
    {
        Serial.print(direction > 0 ? '+' : '-');
        Serial.print((int)(duty * 100L / TOP));
        Serial.print('%');
    }
    else
        Serial.print(F("off"));
    if (stopped)
        Serial.print(F(" STOP"));
    if (fault)
        Serial.print(F(" FAULT"));
    Serial.println();
}

static void outputAt(uint8_t pin, uint8_t level)
{
    digitalWrite(pin, level);
    pinMode(pin, OUTPUT);
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    outputAt(BHI, LOW);
    outputAt(BLO, LOW);
    outputAt(AHI, LOW);
    outputAt(ALO, LOW);
    outputAt(DRIVER_ON, HIGH);
    pinMode(FAULT, INPUT);
    TCCR1A = _BV(WGM11); // up to ICR1 and down again, the pins not connected
    TCCR1B = _BV(WGM13) | _BV(CS10);
    ICR1 = TOP;
    estop.begin();
    statusLed.begin();
    statusLed.set(bsc::StatusLed::Boot);
    Serial.begin(115200);
    bsc::bootWait(estop, 1000, [](bsc::EStop::Event) {}); // nothing is on yet
    attachInterrupt(digitalPinToInterrupt(ESTOP_PIN), onStopChange, CHANGE);
    PCMSK1 = _BV(PCINT8); // A0
    PCICR = _BV(PCIE1);
    wdt_enable(WDTO_250MS);
}

void loop()
{
    wdt_reset();
    const unsigned long now = millis();

    noInterrupts();
    const bool stopSeen = stopEdge, faultSeen = faultEdge;
    stopEdge = faultEdge = false;
    interrupts();
    estop.update(stopSeen || digitalRead(ESTOP_PIN) == LOW, now);
    const bool stopped = estop.asserted();
    const bool faultNow = faultSeen || digitalRead(FAULT) == LOW;
    static bool fault = false; // shown until the next f or r
    fault |= faultNow;
    const bool held = stopped || faultNow;
    if (held)
        off();
    statusLed.set(bsc::StatusLed::stateFor(stopped, fault));

    static unsigned long lastPrint = 0, lastRx = 0;
    static bool wasHeld = true; // so that nothing sent before the start counts
    static bool flood = false;
    int n = Serial.available();
    // A full buffer may have lost an x.
    if (n >= SERIAL_RX_BUFFER_SIZE - 1)
    {
        off();
        flood = true;
    }
    if (n)
        lastRx = now;
    else if (now - lastRx >= RX_IDLE_MS)
        flood = false;
    // What came before the end of a stop, a fault or a flood does not count, whether it has
    // been read or not. The bridge is off by then, so no x is missed.
    if (held || wasHeld || flood)
    {
        while (n--)
            Serial.read();
    }
    else if (n)
    {
        const char c = Serial.read(); // one a pass
        if (c != '\r' && c != '\n')
        {
            command(c, fault);
            lastPrint = now - PRINT_MS;
        }
    }
    wasHeld = held;
    ramp();

    if (now - lastPrint >= PRINT_MS && Serial.availableForWrite() == SERIAL_TX_BUFFER_SIZE - 1)
    {
        lastPrint = now;
        printState(stopped, fault);
    }
}
