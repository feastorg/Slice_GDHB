// The bench sketch against a model of the board: the four inputs of the bridge, gated by the
// stop, and Timer1 with its delay. A test can put a stop or a fault at every single step.
#include <Arduino.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include "check.h"
#include "../../src/main.cpp"

static const int D2 = 2, D6 = 6, D9 = 9, D10 = 10, D11 = 11;

// ---- Timer1: a new duty, and the outputs after they are connected, are right only after a
// full period. Until then the outputs can be anything.
static int d9;               // the duty that is out, in counts
static bool settled = true;  // after a write or a connection: a period has passed
static bool connected() { return TCCR1A & 0xF0; }
static bool sawGlitch, sawShort, sawWrongTimer, sawDrive, sawOpposite, sawDriverOff;
static double lastDrive, biggestStep;

// ---- What the motor gets: -1 to 1 times the supply, 0 also when the bridge is off
static double drive()
{
    if (hostLevel[D2] == LOW || !connected())
        return 0;
    if (hostLevel[D6])
        return d9 / 400.0;
    if (hostLevel[D11])
        return d9 / 400.0 - 1;
    return 0;
}
static bool allLow() { return !connected() && !hostLevel[D6] && !hostLevel[D11] && !hostLevel[D9] && !hostLevel[D10]; }
static void look()
{
    if (hostMode[A1] == OUTPUT && !hostLevel[A1])
        sawDriverOff = true;
    if (hostLevel[D6] && hostLevel[D11])
        sawShort = true;
    if (connected() && (TCCR1A != 0xB2 || TCCR1B != 0x11 || ICR1 != 400 || OCR1A > 400))
        sawWrongTimer = true;
    if (connected() && !settled && (hostLevel[D6] || hostLevel[D11]))
        sawGlitch = true;
    const double now = drive();
    sawDrive |= now != 0;
    sawOpposite |= now * lastDrive < 0;
    if (fabs(now - lastDrive) > biggestStep && now != 0)
        biggestStep = fabs(now - lastDrive);
    lastDrive = now;
}
static void period()
{
    if (OCR1A != OCR1B)
        sawWrongTimer = true;
    d9 = OCR1A;
    settled = true;
    look();
}

// ---- A stop or a fault at step `at`, gone again at once, or staying; or the end of a fault.
// A Fault is over before the interrupt runs, whether it is held up or not.
static int at = 0;
static enum { None, Stop, StopStays, Fault, FaultStays, FaultEnds } what = None;
static bool inHook = false;
static int heldUp = 0; // faults that came with the interrupts off
static void hit()
{
    if (what == Stop || what == StopStays)
    {
        hostLevel[D2] = LOW;
        look();
        hostEdge(); // the falling edge
        if (what == Stop)
        {
            hostLevel[D2] = HIGH;
            look();
            hostEdge();
        }
    }
    else
    {
        hostLevel[A0] = what == FaultStays ? LOW : HIGH;
        heldUp += what == Fault && hostMasked;
        if (hostMasked)
            hostFaultPending = true;
        else
            PCINT1_vect();
    }
}
static void step()
{
    if (inHook || !at || --at)
        return;
    inHook = true;
    hit();
    inHook = false;
}
static void onRegister()
{
    static uint16_t com = 0;
    if (com != (TCCR1A & 0xF0) && connected())
        settled = false;
    com = TCCR1A & 0xF0;
    look();
    step();
}
static int lows; // times that a pin was set LOW
static void onPin(uint8_t pin, int level, int mode)
{
    if (mode == OUTPUT && (pin == D6 || pin == D9 || pin == D10 || pin == D11) && !hostWdtOn && level)
        sawDrive = true; // HIGH before the main loop
    lows += level == LOW;
    look();
    step();
}
static void onDelay(unsigned us)
{
    step();
    if (us >= 100)
        period();
    step();
}

static void run(int ms)
{
    while (ms--)
    {
        hostMs++;
        period();
        loop();
        look();
    }
}
static void send(const char *s)
{
    Serial.in += s;
    run((int)strlen(s));
}
static bool printed(const char *s) { return Serial.out.find(s) != std::string::npos; }
static bool quiet(int ms) // off, and it stays off
{
    bool low = true;
    sawDrive = false;
    while (ms--)
    {
        run(1);
        low &= allLow();
    }
    return low && !sawDrive;
}
static bool ledIs(int r, int g, int b) { return bsc_host_led_frame[1] == r && bsc_host_led_frame[0] == g && bsc_host_led_frame[2] == b; }
static bool ledGreen() { return ledIs(0, 25, 0); }
static bool ledRed() { return ledIs(50, 0, 0); }
static bool ledAmber() { return ledIs(50, 16, 0); }
static void press() { hostLevel[D2] = LOW; hostEdge(); }
static void release() { hostLevel[D2] = HIGH; hostEdge(); }
static void faultOn() { hostLevel[A0] = LOW; PCINT1_vect(); }
static void faultOff() { hostLevel[A0] = HIGH; PCINT1_vect(); }
static bool near(double a, double b) { return fabs(a - b) < 1e-9; }
static void clearState()
{
    at = 0;
    hostLevel[D2] = hostLevel[A0] = HIGH;
    run(200);
    send("x");
    run(200);
}
static void go(const char *way, char to, int ms) // from off
{
    send(way);
    CHECK(near(drive(), 0) && (hostLevel[D6] || hostLevel[D11]));
    const char c[2] = {to, 0};
    send(c);
    run(ms);
}

// Whether the sketch still runs a second after this was typed.
static bool hangs(const char *typed)
{
    fflush(stdout);
    const pid_t child = fork();
    if (!child)
    {
        alarm(1);
        send(typed);
        run(100);
        _exit(0);
    }
    int status;
    waitpid(child, &status, 0);
    return WIFSIGNALED(status) && WTERMSIG(status) == SIGALRM;
}

int main()
{
    hostOnPin = onPin;
    hostOnRegister = onRegister;
    hostOnDelay = onDelay;
    hostOnFault = PCINT1_vect;

    // The start: the four LOW before they are outputs, and only then the driver on.
    hostLevel[D2] = hostLevel[A0] = HIGH;
    hostLevel[D6] = hostLevel[D9] = hostLevel[D10] = hostLevel[D11] = HIGH; // the pins float
    Serial.in = "f5";
    static bool blue = true; // all through the boot wait
    static bool order = true;
    static int reads = 0;
    hostOnRead = [] {
        reads++;
        blue &= ledIs(0, 0, 50);
    };
    hostOnPin = [](uint8_t pin, int level, int mode) {
        if (pin == A1 && (level == HIGH || mode == OUTPUT))
            for (int p : {D6, D9, D10, D11})
                order &= hostMode[p] == OUTPUT && hostLevel[p] == LOW;
        onPin(pin, level, mode);
    };
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    hostOnRead = step;
    hostBeforeWrite = step;
    hostOnPin = onPin;
    CHECK(order && !sawDrive);
    CHECK(blue && reads > 100);
    CHECK(hostMs >= 1000 && estop.asserted() == false);
    CHECK(hostMode[D6] == OUTPUT && hostMode[D9] == OUTPUT && hostMode[D10] == OUTPUT && hostMode[D11] == OUTPUT);
    CHECK(hostMode[A1] == OUTPUT && hostLevel[A1] == HIGH);
    CHECK(hostMode[D2] == INPUT && hostMode[A0] == INPUT);
    CHECK(hostIsrPin == D2 && hostIsrMode == CHANGE && PCMSK1 == 1 && PCICR == 2);
    CHECK(hostWdtWentOff && hostWdtOn && hostWdtTimeout == WDTO_250MS);
    CHECK(quiet(3000) && ledGreen()); // what was sent before the start does not count
    CHECK(hostWdtResets == 3000);

    // The line, once a second.
    run(1000);
    Serial.out.clear();
    run(3000);
    const char *const idle = "D2=1 A0=1 A1=1 D6=0 D9=0% D11=0 motor=off\r\n";
    CHECK(Serial.out == std::string(idle) + idle + idle);

    // A duty does nothing before f or r.
    send("025");
    CHECK(quiet(3000));

    // Forward, with the figures of steps 11 and 13. The ramp: 5 s for the full range.
    biggestStep = 0;
    go("f", '2', 1200);
    CHECK(drive() > 0.23 && drive() < 0.25);
    run(100);
    CHECK(near(drive(), 0.25) && OCR1A == 100);
    Serial.out.clear();
    run(1000);
    CHECK(printed("D2=1 A0=1 A1=1 D6=1 D9=25% D11=0 motor=+25%\r\n"));
    send("5");
    run(1200);
    CHECK(drive() > 0.48 && drive() < 0.5);
    run(100);
    CHECK(near(drive(), 0.5));
    run(3000);
    CHECK(near(drive(), 0.5));
    // Not the other way while it is not at 0, nor while it is on its way.
    send("r");
    run(1000);
    CHECK(near(drive(), 0.5) && !hostLevel[D11]);
    send("0");
    run(1000);
    CHECK(drive() > 0.29 && drive() < 0.31); // down by the ramp too
    send("r");
    run(1);
    CHECK(drive() > 0.28);
    run(1600);
    CHECK(near(drive(), 0) && hostLevel[D6] && connected());
    Serial.out.clear();
    run(1000);
    CHECK(printed("D6=1 D9=0% D11=0 motor=+0%\r\n"));
    // 0 again, but with a new target: still not.
    Serial.in = "5r";
    run(20);
    CHECK(hostLevel[D6] && !hostLevel[D11]);
    send("0");
    run(200);

    lows = 0;
    send("f"); // again: the brake stays on without a gap
    CHECK(lows == 0);

    // Reverse: at 0 % D9 is at 100 %, and it goes down from there.
    sawOpposite = false;
    lastDrive = 0;
    send("r");
    CHECK(near(drive(), 0) && OCR1A == 400 && hostLevel[D11] && !hostLevel[D6]);
    run(3000);
    CHECK(near(drive(), 0));
    Serial.out.clear();
    run(1000);
    CHECK(printed("D6=0 D9=100% D11=1 motor=-0%\r\n"));
    send("2");
    run(1300);
    CHECK(near(drive(), -0.25) && OCR1A == 300);
    Serial.out.clear();
    run(1000);
    CHECK(printed("D2=1 A0=1 A1=1 D6=0 D9=75% D11=1 motor=-25%\r\n"));
    send("5");
    run(1300);
    CHECK(near(drive(), -0.5));
    send("f");
    CHECK(hostLevel[D11] && near(drive(), -0.5));
    send("0");
    run(2600);
    CHECK(near(drive(), 0));
    send("f");
    CHECK(near(drive(), 0) && hostLevel[D6] && !hostLevel[D11]);
    CHECK(biggestStep <= 1 / 400.0 + 1e-9); // in no pass more than one count, in all this
    // x at once, from anything; the same letter again changes nothing.
    for (const char *way : {"f", "r"})
    {
        send("x");
        go(way, '5', 3000);
        send(way);
        CHECK(near(fabs(drive()), 0.5));
        Serial.in = "x";
        run(1);
        CHECK(allLow() && quiet(3000));
        Serial.in = "f5x"; // behind what is unread
        run(3);
        CHECK(allLow() && quiet(1000));
        send("025");
        CHECK(quiet(1000)); // no duty is left behind
    }
    // Other characters and line ends do nothing.
    send("\r\nFRX13abHAnG 9");
    CHECK(quiet(1000));

    // A stop and a fault at every stage of a ramp, up and down, in both directions. The
    // interrupt alone, before any pass.
    int stages = 0;
    for (const char *way : {"f", "r"})
        for (int kind = 0; kind < 4; kind++)
            for (int ms = 0; ms < 5400; ms += 270)
            {
                clearState();
                go(way, '5', ms < 2700 ? ms : 2700);
                if (ms >= 2700)
                {
                    send("0");
                    run(ms - 2700);
                }
                what = kind == 0 ? Stop : kind == 1 ? StopStays : kind == 2 ? Fault : FaultStays;
                hit();
                CHECK(allLow());
                run(1);
                CHECK(kind < 2 ? ledRed() : ledAmber());
                run(100);
                if (kind == 1)
                    release();
                if (kind == 3)
                    faultOff();
                CHECK(quiet(3000));
                CHECK(kind < 2 ? ledGreen() : ledAmber());
                send("025");
                CHECK(quiet(100));
                send(way); // and a new command works, from 0 %
                run(1);
                CHECK(connected() && near(drive(), 0) && ledGreen());
                stages++;
            }

    // The same at every single step of the passes that take a command and that ramp.
    int places = 0;
    for (const char *way : {"f", "r"})
        for (int kind = 0; kind < 4; kind++)
            for (int from = 0; from < 3; from++) // f or r from off, over the other one; a ramp
                for (int n = 1;; n++)
                {
                    clearState();
                    if (from == 1)
                        send(*way == 'f' ? "r" : "f");
                    if (from == 2)
                        go(way, '5', 1000);
                    what = kind == 0 ? Stop : kind == 1 ? StopStays : kind == 2 ? Fault : FaultStays;
                    at = n;
                    Serial.in = from == 2 ? "" : way;
                    for (int i = 0; at && i < (from == 2 ? 13 : 1); i++)
                        run(1);
                    if (!at)
                        CHECK(allLow()); // at the end of the same pass
                    if (at) // past the last step
                    {
                        at = 0;
                        break;
                    }
                    run(1);
                    CHECK(allLow());
                    run(100);
                    hostLevel[D2] = hostLevel[A0] = HIGH;
                    hostEdge();
                    CHECK(quiet(200));
                    places++;
                }
    clearState();
    CHECK(places > 300 && heldUp > 0);

    // A fault that ends at any single step while an f waits: it stays off, and the next f counts.
    int ends = 0;
    for (int n = 1;; n++)
    {
        clearState();
        faultOn();
        run(100);
        what = FaultEnds;
        at = n;
        Serial.in = "f";
        run(1);
        if (at) // past the last step
            break;
        CHECK(allLow());
        Serial.in += "f"; // sent before the first pass after the end
        run(1);
        CHECK(quiet(100) && ledAmber());
        send("f");
        run(1);
        CHECK(connected() && hostLevel[D6] && ledGreen());
        ends++;
    }
    clearState();
    CHECK(ends > 5);

    // What was sent before a stop or a fault was over, read or unread, does not count.
    for (int hold = 0; hold < 2; hold++)
        for (const char *old : {"f", "r", "f5", "r2", "xf5"})
            for (int unread = 0; unread < 2; unread++)
            {
                hold ? faultOn() : press();
                run(100);
                if (!unread)
                    send(old);
                hold ? faultOff() : release();
                do // the last of these passes is the first after the end
                {
                    if (unread)
                        Serial.in = old;
                    run(1);
                } while (estop.asserted());
                CHECK(Serial.in.empty() && quiet(300));
                send("f");
                CHECK(connected());
                send("x");
            }

    // The lines and colours with a stop, a fault, and both. A level without an edge too.
    hostLevel[A0] = LOW;
    run(1);
    CHECK(ledAmber());
    Serial.out.clear();
    run(1000);
    CHECK(printed("D2=1 A0=0 A1=1 D6=0 D9=0% D11=0 motor=off FAULT\r\n"));
    send("f5r2");
    CHECK(quiet(1000)); // refused
    press();
    Serial.out.clear();
    run(1001);
    CHECK(ledRed() && printed("D2=0 A0=0 A1=1 D6=0 D9=0% D11=0 motor=off STOP FAULT\r\n"));
    faultOff();
    release();
    run(100);
    CHECK(ledAmber()); // to see that there was one
    send("f");
    run(1);
    CHECK(ledGreen() && connected());
    hostLevel[D2] = LOW;
    run(1);
    CHECK(ledRed() && allLow());
    clearState();

    // A full receive buffer: off, and nothing until it has been quiet for 100 ms.
    go("f", '5', 3000);
    Serial.in = std::string(62, 'b');
    run(1);
    CHECK(near(drive(), 0.5));
    Serial.in = std::string(61, 'b') + "f5";
    run(1);
    CHECK(allLow() && Serial.in.empty());
    for (int i = 0; i < 10; i++)
    {
        Serial.in = "f5";
        run(99);
    }
    CHECK(allLow());
    run(2);
    send("f");
    CHECK(connected());
    send("x");

    // Printing waits for an empty buffer, and holds nothing up.
    Serial.room = 62;
    Serial.out.clear();
    run(3000);
    CHECK(Serial.out.empty());
    go("f", '5', 3000);
    CHECK(near(drive(), 0.5));
    press();
    CHECK(allLow());
    release();
    Serial.room = 63;
    run(100);
    CHECK(printed("motor=off"));

    // HANG, and nothing near it. The PWM goes on until the watchdog's reset.
    CHECK(hangs("HANG") && hangs("HHANG") && hangs("HA\r\nNG") && hangs("f5HANG"));
    CHECK(!hangs("hang") && !hangs("HAN") && !hangs("HAANG") && !hangs("H A N G") && !hangs("ANGH"));
    press();
    CHECK(!hangs("HANG")); // not in a stop
    clearState();

    CHECK(!sawGlitch);     // leg B never on before Timer1's outputs are right
    CHECK(!sawShort);      // never both sides of leg B
    CHECK(!sawWrongTimer); // complementary, 20 kHz, both duties the same
    CHECK(!sawOpposite);
    CHECK(!sawDriverOff);
    printf("%d stages of a ramp, %d single steps, %d ends of a fault\n", stages, places, ends);
    return checkReport("test_sketch");
}
