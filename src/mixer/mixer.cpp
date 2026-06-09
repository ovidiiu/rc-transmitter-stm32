#include "mixer.h"

void Mixer::begin() {
    memset(&model, 0, sizeof(model));
    strncpy(model.name, "Default", MODEL_NAME_LEN);

    // Default: sticks 1:1 on CH1-4, wheel on CH5, switches on CH6-8
    model.mixes[0][0] = {SRC_AIL,   100, 0, true};
    model.mixes[1][0] = {SRC_ELE,   100, 0, true};
    model.mixes[2][0] = {SRC_THR,   100, 0, true};
    model.mixes[3][0] = {SRC_RUD,   100, 0, true};
    model.mixes[4][0] = {SRC_WHEEL, 100, 0, true};
    model.mixes[5][0] = {SRC_SW_1,  100, 0, true};
    model.mixes[6][0] = {SRC_SW_2,  100, 0, true};
    model.mixes[7][0] = {SRC_SW_3,  100, 0, true};
}

void Mixer::setInput(uint8_t src, int16_t value) {
    if (src < SRC_MAX) _inputs[src] = value;
}

void Mixer::run() {
    for (uint8_t ch = 0; ch < CRSF_NUM_CHANNELS; ch++) {
        int32_t sum = 0;
        bool active = false;

        for (uint8_t m = 0; m < MAX_MIXES_PER_CH; m++) {
            MixEntry &mix = model.mixes[ch][m];
            if (!mix.enabled || mix.source == SRC_NONE) continue;

            int32_t val = _inputs[mix.source];
            val = (val * mix.weight) / 100;
            val += (mix.offset * 1024) / 100;
            sum += val;
            active = true;
        }

        _outputs[ch] = active ? constrain(sum, -1024, 1024) : 0;
    }
}

int16_t Mixer::getOutput(uint8_t ch) {
    return (ch < CRSF_NUM_CHANNELS) ? _outputs[ch] : 0;
}

uint16_t Mixer::getOutputCRSF(uint8_t ch) {
    return map(getOutput(ch), -1024, 1024, CRSF_CHANNEL_MIN, CRSF_CHANNEL_MAX);
}
