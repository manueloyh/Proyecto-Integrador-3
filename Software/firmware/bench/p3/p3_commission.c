#include "p3.h"
/* Legacy 16-bit control-gear commands, common to the LCM-40DA profile.
 * INITIALISE and RANDOMISE are adjacent identical pairs. No RESET, scene,
 * or power-on-level writes in commissioning. Local fade setup is a separate
 * addressed operation; illumination is also explicit. */
volatile P3LightStatus g_p3_light = {.version = 1};
volatile P3DriverStatus g_p3_driver = {.version = 1};
#define TERMINATE 0xa100u
#define INITIALISE 0xa500u
#define RANDOMISE 0xa700u
#define COMPARE 0xa900u
#define WITHDRAW 0xab00u

typedef struct {
    P3Port port;
    volatile P3Mailbox *box;
    uint32_t started;
    P3Result error;
    uint8_t answer;
} Session;
static bool alive(Session *s) {
    if (s->port.millis(s->port.context) - s->started >= P3_DEADLINE_MS) {
        s->error = P3_DEADLINE;
        return false;
    }
    return true;
}
static bool delay(Session *s, uint32_t ms) {
    if (!alive(s) || !s->port.wait_ms(s->port.context, ms)) {
        if (s->error == P3_OK) s->error = P3_IO_ERROR;
        return false;
    }
    return alive(s);
}
static P3Wire frame(Session *s, uint16_t word, bool response) {
    if (!alive(s)) return P3_TRANSPORT_ERROR;
    s->box->last_tx = word;
    s->box->last_rx = 0x100u; /* Silence is never a numeric zero reply. */
    ++s->box->frames;
    P3Wire r = s->port.exchange(s->port.context, word, response, &s->answer);
    if (!alive(s)) return P3_TRANSPORT_ERROR;
    if (!response && r != P3_SILENT) {
        s->error = P3_IO_ERROR;
        return r;
    }
    if (r == P3_ANSWER) {
        ++s->box->answers;
        s->box->last_rx = s->answer;
    } else if (r == P3_CORRUPT) s->error = P3_BAD_REPLY;
    else if (r == P3_TRANSPORT_ERROR) s->error = P3_IO_ERROR;
    else if (!response && r != P3_SILENT) s->error = P3_IO_ERROR;
    return r;
}
static bool send(Session *s, uint16_t word) {
    return frame(s, word, false) == P3_SILENT && s->error == P3_OK;
}
static int yes(Session *s, uint16_t word) {
    P3Wire r = frame(s, word, true);
    if (s->error != P3_OK) return -1;
    if (r == P3_SILENT) return 0;
    if (r == P3_ANSWER && s->answer == 0xff) return 1;
    s->error = P3_BAD_REPLY;
    return -1;
}
static bool search(Session *s, uint32_t address) {
    return send(s, (uint16_t)(0xb100u | (address >> 16))) &&
           send(s, (uint16_t)(0xb300u | ((address >> 8) & 255u))) &&
           send(s, (uint16_t)(0xb500u | (address & 255u)));
}
static bool verify(Session *s, unsigned address) {
    uint16_t query = (uint16_t)(((address * 2u + 1u) << 8) | 0x91u);
    for (unsigned n = 0; n < 10; ++n) {
        if (n && !delay(s, 1000)) return false;
        if (yes(s, query) != 1) {
            if (s->error == P3_OK) s->error = P3_VERIFY_FAILED;
            return false;
        }
        ++s->box->verified;
    }
    return true;
}
static bool query_level(Session *s, uint16_t word, volatile uint32_t *destination) {
    if (frame(s, word, true) != P3_ANSWER) {
        if (s->error == P3_OK) s->error = P3_NO_REPLY;
        return false;
    }
    *destination = s->answer;
    return true;
}
static void light_off(Session *s, uint16_t addressed_command) {
    /* Cleanup has its own bounded transport calls; preserve the first error.
     * An OFF attempt cannot guarantee darkness after a bus/CPU failure. */
    P3Result earlier = s->error;
    Session cleanup = {s->port, s->box, s->port.millis(s->port.context), P3_OK, 0};
    ++g_p3_light.off_attempted;
    if (send(&cleanup, addressed_command) &&
        query_level(&cleanup, (uint16_t)(addressed_command | 0xa0u), &g_p3_light.off_level) && g_p3_light.off_level != 0)
        cleanup.error = P3_VERIFY_FAILED;
    s->error = earlier != P3_OK ? earlier : cleanup.error;
}
static void light(Session *s, unsigned address, unsigned requested, bool use_maximum) {
    uint16_t direct_arc = (uint16_t)(address << 9);
    uint16_t addressed_command = (uint16_t)(direct_arc | 0x0100u);
    g_p3_light = (P3LightStatus){1, use_maximum ? 0x100u : requested, 0x100u, 0x100u,
                               0x100u, 0x100u, 0x100u, 0};
    if (requested || use_maximum) {
        if (yes(s, (uint16_t)(addressed_command | 0x91u)) != 1) {
            if (s->error == P3_OK) s->error = P3_NO_REPLY;
            goto cleanup;
        }
        if (!query_level(s, (uint16_t)(addressed_command | 0xa2u), &g_p3_light.minimum) ||
            !query_level(s, (uint16_t)(addressed_command | 0xa1u), &g_p3_light.maximum)) goto cleanup;
        if (!g_p3_light.minimum || g_p3_light.maximum > 254u ||
            g_p3_light.minimum > g_p3_light.maximum ||
            (!use_maximum && g_p3_light.minimum > P3_LIGHT_MAX)) {
            s->error = P3_VERIFY_FAILED;
            goto cleanup;
        }
        if (use_maximum) {
            requested = g_p3_light.maximum;
            g_p3_light.requested = requested;
        }
        unsigned expected = requested < g_p3_light.minimum ? g_p3_light.minimum : requested;
        if (expected > g_p3_light.maximum) expected = g_p3_light.maximum;
        g_p3_light.expected = expected;
        light_off(s, addressed_command); /* Start from OFF, checked before applying a level. */
        if (s->error != P3_OK) goto cleanup;
        g_p3_light.off_level = 0x100u; /* Final OFF readback still pending. */
        /* RECALL MAX LEVEL bypasses the configured fade time for this pulse. */
        uint16_t light_word = use_maximum ? (uint16_t)(addressed_command | 0x05u) :
                                           (uint16_t)(direct_arc | requested);
        if (!send(s, light_word) || !delay(s, P3_LIGHT_MS)) goto cleanup;
        if (query_level(s, (uint16_t)(addressed_command | 0xa0u), &g_p3_light.observed) &&
            g_p3_light.observed != expected) s->error = P3_VERIFY_FAILED;
    }
cleanup:
    light_off(s, addressed_command);
}
static void reset_result(volatile P3Mailbox *box) {
    box->frames = box->answers = box->present_lo = box->present_hi = 0;
    box->verified = box->elapsed_ms = 0;
    box->random_address = 0x1000000u;
    box->old_short = box->new_short = 0x100u;
}
static uint16_t gear_command(unsigned address) {
    return (uint16_t)((address * 2u + 1u) << 8);
}
static bool read_actual(Session *s, uint16_t command) {
    if (!query_level(s, (uint16_t)(command | 0xa0u), &g_p3_driver.actual_level) ||
        !query_level(s, (uint16_t)(command | 0x90u), &g_p3_driver.gear_status)) return false;
    if (g_p3_driver.actual_level > 254u) { s->error=P3_BAD_REPLY; return false; }
    return true;
}
P3Result p3_set_output(P3Port port, volatile P3Mailbox *box, unsigned address, unsigned level) {
    if (!box || !port.exchange || !port.millis || !port.wait_ms ||
        address > 63u || level > 254u)
        return P3_BAD_COMMAND;
    Session s = {port, box, port.millis(port.context), P3_OK, 0};
    reset_result(box);
    g_p3_driver.actual_level = g_p3_driver.gear_status = 0x100u;
    uint16_t command = gear_command(address);
    uint16_t output = level ? (uint16_t)((address << 9) | level) : command;
    if (send(&s, output) && read_actual(&s, command) &&
        !level && g_p3_driver.actual_level != 0)
        s.error = P3_VERIFY_FAILED;
    box->elapsed_ms = port.millis(port.context) - s.started;
    return s.error;
}
P3Result p3_send_output(P3Port port, volatile P3Mailbox *box, unsigned address, unsigned level) {
    if (!box || !port.exchange || !port.millis || !port.wait_ms ||
        address>63u || level>254u) return P3_BAD_COMMAND;
    Session s={port,box,port.millis(port.context),P3_OK,0};
    reset_result(box);
    uint16_t output=level ? (uint16_t)((address<<9)|level) : gear_command(address);
    (void)send(&s,output);
    box->elapsed_ms=port.millis(port.context)-s.started;
    return s.error;
}
P3Result p3_query_driver(P3Port port, volatile P3Mailbox *box, unsigned address, bool profile) {
    if (!box || !port.exchange || !port.millis || !port.wait_ms || address > 63u)
        return P3_BAD_COMMAND;
    Session s = {port, box, port.millis(port.context), P3_OK, 0};
    reset_result(box);
    uint16_t command = gear_command(address);
    if (profile) {
        g_p3_driver = (P3DriverStatus){1,0x100u,0x100u,0x100u,0x100u,0x100u};
        if (yes(&s, (uint16_t)(command | 0x91u)) != 1) {
            if (s.error == P3_OK) s.error = P3_NO_REPLY;
        } else if (query_level(&s, (uint16_t)(command | 0xa2u), &g_p3_driver.minimum) &&
                   query_level(&s, (uint16_t)(command | 0xa1u), &g_p3_driver.maximum) &&
                   query_level(&s, (uint16_t)(command | 0xa5u), &g_p3_driver.fade_time_rate))
            (void)read_actual(&s, command);
    } else {
        g_p3_driver.actual_level = g_p3_driver.gear_status = 0x100u;
        (void)read_actual(&s, command);
    }
    box->elapsed_ms = port.millis(port.context) - s.started;
    return s.error;
}
P3Result p3_set_fade_time(P3Port port, volatile P3Mailbox *box, unsigned address, unsigned code) {
    if (!box || !port.exchange || !port.millis || !port.wait_ms ||
        address>63u || code>15u) return P3_BAD_COMMAND;
    Session s={port,box,port.millis(port.context),P3_OK,0};
    reset_result(box);
    uint16_t command=gear_command(address);
    g_p3_driver.fade_time_rate=0x100u;
    if (!query_level(&s,(uint16_t)(command|0xa5u),&g_p3_driver.fade_time_rate))
        goto done;
    unsigned before=g_p3_driver.fade_time_rate;
    if ((before>>4)==code) goto done; /* No EEPROM write when already configured. */
    /* DTR0 is broadcast even though STORE and queries use one short address. */
    if (!send(&s,(uint16_t)(0xa300u|code))) goto done;
    volatile uint32_t dtr=0x100u;
    if (!query_level(&s,(uint16_t)(command|0x98u),&dtr)) goto done;
    if (dtr!=code) { s.error=P3_VERIFY_FAILED; goto done; }
    uint32_t pair_started=port.millis(port.context);
    if (!send(&s,(uint16_t)(command|0x2eu))) goto done;
    if (port.millis(port.context)-pair_started>=100u) {
        s.error=P3_IO_ERROR;
        goto done; /* Do not complete an expired send-twice window. */
    }
    if (!send(&s,(uint16_t)(command|0x2eu))) goto done;
    g_p3_driver.fade_time_rate=0x100u;
    if (query_level(&s,(uint16_t)(command|0xa5u),&g_p3_driver.fade_time_rate) &&
        g_p3_driver.fade_time_rate!=((code<<4)|(before&15u)))
        s.error=P3_VERIFY_FAILED;
done:
    box->elapsed_ms=port.millis(port.context)-s.started;
    return s.error;
}
P3Result p3_execute(P3Port port, volatile P3Mailbox *box, uint32_t operation) {
    if (operation == 9 || operation == 10)
        return p3_query_driver(port, box, 0, operation == 9);
    if (!box || !port.exchange || !port.millis || !port.wait_ms)
        return P3_BAD_COMMAND;
    Session s = {port, box, port.millis(port.context), P3_OK, 0};
    bool initialised = false;
    reset_result(box);
    if (operation == 8) {
        /* Single physical gear bench only: independent of short address.
         * Read-only presence query, never commissioning or illumination. */
        if (yes(&s, 0xff91u) != 1 && s.error == P3_OK) s.error = P3_NO_REPLY;
        goto finish;
    }
    /* Preserve the driver-0 mailbox operations. Driver 1 uses op12 for OFF
     * and op13 with an 8-bit level in the upper byte for a timed pulse. */
    unsigned opcode = operation & 255u;
    unsigned level = operation >> 8;
    if (operation == 6 || operation == 12) {
        light(&s, operation == 12, 0, false);
        goto finish;
    }
    if ((opcode == 7 || opcode == 13) && level >= 1 && level <= P3_LIGHT_MAX) {
        light(&s, opcode == 13, level, false);
        goto finish;
    }
    if (operation == 14 || operation == 15) {
        light(&s, operation - 14, 0, true);
        goto finish;
    }
    if (operation < 1 || operation > 5) return P3_BAD_COMMAND;
    if (operation >= 4) {
        (void)verify(&s, operation - 4);
        goto finish;
    }
    /* Read existing addresses before changing anything. With physical one-gear
     * isolation a reply identifies its old address, without guessing silence. */
    unsigned found = 0;
    for (unsigned a = 0; a < 64; ++a) {
        int present = yes(&s, (uint16_t)(((a * 2u + 1u) << 8) | 0x91u));
        if (present < 0) goto finish;
        if (present) {
            if (a < 32) box->present_lo |= 1u << a;
            else box->present_hi |= 1u << (a - 32);
            box->old_short = a;
            ++found;
        }
    }
    if (operation == 1) goto finish; /* Scan success does not assert a gear exists. */
    if (found > 1) { s.error = P3_MULTIPLE; goto finish; }
    /* Best-effort lamp OFF is not a power-on guarantee. */
    if (!send(&s, 0xff00u) || !send(&s, TERMINATE)) goto finish;
    initialised = true; /* Cleanup also attempted if the pair fails midway. */
    if (!send(&s, INITIALISE) || !send(&s, INITIALISE) ||
        !send(&s, RANDOMISE) || !send(&s, RANDOMISE) || !delay(&s, 150))
        goto finish;
    if (!search(&s, 0xffffffu)) goto finish;
    int present = yes(&s, COMPARE);
    if (present != 1) {
        if (s.error == P3_OK) s.error = P3_NO_REPLY;
        goto finish;
    }
    uint32_t low = 0, high = 0xffffffu;
    while (low < high) {
        uint32_t mid = low + (high - low) / 2;
        if (!search(&s, mid)) goto finish;
        int match = yes(&s, COMPARE);
        if (match < 0) goto finish;
        if (match) high = mid; else low = mid + 1;
    }
    box->random_address = low;
    if (!search(&s, low) || yes(&s, COMPARE) != 1) {
        if (s.error == P3_OK) s.error = P3_VERIFY_FAILED;
        goto finish;
    }
    /* Preflight: withdraw this random address and reject another responder
     * before programming a short address. Re-INITIALISE restores participation
     * without RANDOMISE, preserving the address just found. Physical isolation
     * remains mandatory: equal random addresses cannot be distinguished. */
    if (!send(&s, WITHDRAW) || !search(&s, 0xffffffu)) goto finish;
    present = yes(&s, COMPARE);
    if (present < 0) goto finish;
    if (present) { s.error = P3_MULTIPLE; goto finish; }
    if (!send(&s, TERMINATE) || !send(&s, INITIALISE) || !send(&s, INITIALISE) ||
        !search(&s, low)) goto finish;
    if (yes(&s, COMPARE) != 1) {
        if (s.error == P3_OK) s.error = P3_VERIFY_FAILED;
        goto finish;
    }
    unsigned address = operation - 2;
    uint8_t encoded = (uint8_t)(address * 2u + 1u);
    if (!send(&s, (uint16_t)(0xb700u | encoded))) goto finish;
    box->new_short = address; /* Write attempted; success still requires replies. */
    if (yes(&s, (uint16_t)(0xb900u | encoded)) != 1) {
        if (s.error == P3_OK) s.error = P3_VERIFY_FAILED;
        goto finish;
    }
    if (frame(&s, 0xbb00u, true) != P3_ANSWER || s.answer != encoded) {
        if (s.error == P3_OK) s.error = P3_VERIFY_FAILED;
        goto finish;
    }
    if (!send(&s, TERMINATE)) goto finish;
    initialised = false;
    (void)verify(&s, address);
finish:
    if (initialised) {
        /* One bounded cleanup attempt, including on an expired session. Keep
         * the original failure even if cleanup itself succeeds or fails. */
        uint8_t ignored = 0;
        P3Wire cleanup = port.exchange(port.context, TERMINATE, false, &ignored);
        if (s.error == P3_OK && cleanup != P3_SILENT) s.error = P3_IO_ERROR;
    }
    box->elapsed_ms = port.millis(port.context) - s.started;
    return s.error;
}
