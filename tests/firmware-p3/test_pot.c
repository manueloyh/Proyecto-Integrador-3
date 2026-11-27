#include "p3_pot.h"
#include <stdio.h>

static unsigned checks;
#define CHECK(value) do { ++checks; if (!(value)) { \
    fprintf(stderr, "FAIL pot line %d: %s\n", __LINE__, #value); return 1; \
} } while (0)

static void settle(P3Pot *pot, unsigned adc) {
    for (unsigned i=0; i<5; ++i) (void)p3_pot_sample(pot, adc);
}

int main(void) {
    P3Pot pot;
    p3_pot_init(&pot, 100, 1100, false);
    CHECK(p3_pot_level(&pot, 149, 254)==P3_POT_LEVEL_UNKNOWN);
    for (unsigned i=0; i<3; ++i) CHECK(!p3_pot_sample(&pot, 600));
    CHECK(!pot.ready && pot.valid_samples==3);
    CHECK(p3_pot_sample(&pot, 600) && pot.ready && pot.filtered==600);
    CHECK(pot.percent==50 && pot.committed_position==2048 && pot.revision==1);
    CHECK(p3_pot_level(&pot, 149, 254)==202);
    CHECK(p3_pot_level(&pot, 100, 230)==165);
    CHECK(p3_pot_level(&pot, 230, 230)==230);
    CHECK(p3_pot_level(&pot, 0, 254)==P3_POT_LEVEL_UNKNOWN);
    CHECK(p3_pot_level(&pot, 200, 149)==P3_POT_LEVEL_UNKNOWN);
    CHECK(p3_pot_level(&pot, 149, 255)==P3_POT_LEVEL_UNKNOWN);

    p3_pot_init(&pot, 0, 1000, false);
    settle(&pot, 500);
    unsigned revision=pot.revision;
    settle(&pot, 503);
    CHECK(pot.revision==revision && p3_pot_level(&pot, 149, 254)==202);
    settle(&pot, 510);
    CHECK(pot.revision>revision && p3_pot_level(&pot, 149, 254)>202);
    unsigned position=pot.committed_position;
    CHECK(!p3_pot_sample(&pot, 65536) && !pot.ready && pot.valid_samples==0);
    CHECK(pot.rejected_samples==1 && pot.committed_position==position);
    for (unsigned i=0; i<3; ++i) (void)p3_pot_sample(&pot, 0);
    CHECK(!pot.ready);
    CHECK(p3_pot_sample(&pot, 0) && p3_pot_level(&pot, 149, 254)==149);

    /* The deadband must not prevent reaching either calibrated endpoint. */
    p3_pot_init(&pot, 0, 1000, false);
    settle(&pot, 3);
    CHECK(pot.committed_position>0 && pot.committed_position<P3_POT_HYSTERESIS);
    settle(&pot, 0);
    CHECK(pot.committed_position==0 && p3_pot_level(&pot, 149, 254)==149);
    settle(&pot, 997);
    CHECK(pot.committed_position<P3_POT_POSITION_MAX);
    settle(&pot, 1000);
    CHECK(pot.committed_position==P3_POT_POSITION_MAX && p3_pot_level(&pot, 149, 254)==254);

    const unsigned invalid[][2]={{500, 500}, {600, 500}, {0, 4096}};
    for (unsigned i=0; i<sizeof invalid/sizeof invalid[0]; ++i) {
        p3_pot_init(&pot, invalid[i][0], invalid[i][1], false);
        settle(&pot, 500);
        CHECK(!pot.ready && pot.rejected_samples==5 && pot.accepted_samples==0);
    }

    /* Cover the complete ADC space, both directions and the DALI range. */
    unsigned previous=0;
    unsigned previous_level=0;
    unsigned previous_reversed=100;
    bool seen[255]={false};
    for (unsigned raw=0; raw<=4095; ++raw) {
        p3_pot_init(&pot, 0, 4095, false);
        settle(&pot, raw);
        unsigned level=p3_pot_level(&pot, 1, 254);
        CHECK(pot.ready && pot.percent<=100 && pot.percent>=previous &&
              level>=previous_level && level>=1 && level<=254);
        seen[level]=true;
        previous=pot.percent;
        previous_level=level;
        p3_pot_init(&pot, 0, 4095, true);
        settle(&pot, raw);
        CHECK(pot.ready && pot.percent<=previous_reversed);
        previous_reversed=pot.percent;
    }
    CHECK(previous==100 && previous_reversed==0);
    for (unsigned level=1; level<=254; ++level) CHECK(seen[level]);

    /* Reproduce physical endpoint windows with the board's saved defaults. */
    p3_pot_init(&pot, P3_POT_DEFAULT_MIN, P3_POT_DEFAULT_MAX, false);
    const unsigned measured_low[4]={27,28,28,29};
    const unsigned measured_high[4]={2003,2002,2005,2002};
    for (unsigned i=0;i<4;++i) p3_pot_sample(&pot,measured_low[i]);
    CHECK(pot.ready && pot.filtered==28 && pot.percent==0);
    CHECK(p3_pot_level(&pot,149,254)==149);
    CHECK(p3_pot_level(&pot,100,230)==100);
    for (unsigned i=0;i<4;++i) p3_pot_sample(&pot,measured_high[i]);
    CHECK(pot.filtered==2003 && pot.percent==100);
    CHECK(p3_pot_level(&pot,149,254)==254);
    CHECK(p3_pot_level(&pot,100,230)==230);
    settle(&pot,1015);
    CHECK(pot.percent==50 && p3_pot_level(&pot,149,254)==202);
    CHECK(p3_pot_level(&pot,100,230)==165);

    /* Mounted profile: same measured ADC endpoints, opposite useful direction. */
    p3_pot_init(&pot,P3_POT_DEFAULT_MIN,P3_POT_DEFAULT_MAX,P3_POT_DEFAULT_REVERSED);
    CHECK(pot.reversed==1);
    for (unsigned i=0;i<4;++i) p3_pot_sample(&pot,measured_low[i]);
    CHECK(pot.ready && pot.filtered==28 && pot.percent==100 && !pot.output_off);
    CHECK(p3_pot_output(pot.committed_position,pot.output_off,149,254)==254);
    CHECK(p3_pot_output(pot.committed_position,pot.output_off,100,230)==230);
    for (unsigned i=0;i<4;++i) p3_pot_sample(&pot,measured_high[i]);
    CHECK(pot.filtered==2003 && pot.percent==0 && pot.output_off);
    CHECK(p3_pot_output(pot.committed_position,pot.output_off,149,254)==0);
    CHECK(p3_pot_output(pot.committed_position,pot.output_off,100,230)==0);
    /* Hysteresis still applies after reversing the normalized position. */
    settle(&pot,1970); CHECK(pot.output_off);
    settle(&pot,1940); CHECK(!pot.output_off);
    settle(&pot,1957); CHECK(!pot.output_off);
    settle(&pot,1961); CHECK(pot.output_off);
    settle(&pot,1957); CHECK(pot.output_off);
    settle(&pot,1940); CHECK(!pot.output_off);

    /* Nominal 1k rheostat calibration saturates valid readings at both ends. */
    p3_pot_init(&pot, 100, 2100, false);
    settle(&pot, 0);
    CHECK(p3_pot_level(&pot, 149, 254)==149);
    settle(&pot, 4095);
    CHECK(p3_pot_level(&pot, 149, 254)==254);

    p3_pot_init(&pot, 0, 1000, false);
    p3_pot_tick(&pot, 0);
    CHECK(pot.accepted_samples==0);
    pot.simulation_enabled=1;
    pot.simulated_adc=500;
    p3_pot_tick(&pot, 0);
    p3_pot_tick(&pot, P3_POT_SAMPLE_MS-1);
    CHECK(pot.accepted_samples==1);
    p3_pot_tick(&pot, P3_POT_SAMPLE_MS);
    p3_pot_tick(&pot, 100000);
    CHECK(pot.accepted_samples==3); /* No invented readings after a delay. */
    p3_pot_init(&pot, 0, 1000, false);
    pot.simulation_enabled=1;
    pot.simulated_adc=1000;
    p3_pot_tick(&pot, UINT32_MAX-(P3_POT_SAMPLE_MS-2u));
    p3_pot_tick(&pot, 0);
    CHECK(pot.accepted_samples==1);
    p3_pot_tick(&pot, 1);
    CHECK(pot.accepted_samples==2);
    /* OFF band with hysteresis, including crossings smaller than the filter deadband. */
    p3_pot_init(&pot,0,4095,false);
    settle(&pot,120); CHECK(pot.output_off);
    settle(&pot,200); CHECK(!pot.output_off);
    settle(&pot,90); CHECK(!pot.output_off);
    revision=pot.revision;
    settle(&pot,82); CHECK(pot.output_off && pot.revision>revision);
    settle(&pot,120); CHECK(pot.output_off);
    revision=pot.revision;
    settle(&pot,123); CHECK(!pot.output_off && pot.revision>revision);
    settle(&pot,100); CHECK(!pot.output_off); /* Hold previous state between thresholds. */
    settle(&pot,0); CHECK(pot.output_off);
    CHECK(p3_pot_output(0,true,149,254)==0);
    CHECK(p3_pot_output(123,false,149,254)==149);
    CHECK(p3_pot_output(90,false,149,254)==149);
    CHECK(p3_pot_output(4095,false,149,254)==254);
    CHECK(p3_pot_output(4095,false,100,230)==230);
    CHECK(p3_pot_output(2048,false,149,254)==200);
    CHECK(p3_pot_output(2048,false,100,230)==163);
    CHECK(p3_pot_output(4096,true,149,254)==P3_POT_LEVEL_UNKNOWN);
    CHECK(p3_pot_output(100,false,0,254)==P3_POT_LEVEL_UNKNOWN);
    CHECK(p3_pot_output(100,false,230,100)==P3_POT_LEVEL_UNKNOWN);
    CHECK(p3_pot_output(100,false,100,255)==P3_POT_LEVEL_UNKNOWN);
    unsigned last=0;
    for (unsigned position=P3_POT_ON_POSITION;position<=4095;++position) {
        unsigned level=p3_pot_output(position,false,1,254);
        CHECK(level>=last && level>=1 && level<=254); last=level;
    }
    CHECK(last==254);
    printf("Progressive potentiometer ADC: %u checks OK; filtering, calibration, hysteresis and timing\n", checks);
    return 0;
}
