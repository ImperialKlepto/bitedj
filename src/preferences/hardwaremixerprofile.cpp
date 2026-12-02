#include "preferences/hardwaremixerprofile.h"

#include <limits>

#include "audio/types.h"

namespace HardwareMixerProfile {

bool fits(int deviceOutputChannels, int channelBase, int deckCount) {
    return deckCount > 0 && channelBase >= 0 &&
            channelBase + channelsFor(deckCount) <= deviceOutputChannels;
}

QList<AudioOutput> deckOutputs(int channelBase, int deckCount) {
    QList<AudioOutput> outputs;
    // AudioOutput holds the channel base in an unsigned char.
    if (deckCount <= 0 || channelBase < 0 ||
            channelBase + channelsFor(deckCount) >
                    std::numeric_limits<unsigned char>::max()) {
        return outputs;
    }
    outputs.reserve(deckCount);
    for (int deck = 0; deck < deckCount; ++deck) {
        outputs.append(AudioOutput(AudioPathType::Deck,
                static_cast<unsigned char>(channelBase + 2 * deck),
                mixxx::audio::ChannelCount::stereo(),
                static_cast<unsigned char>(deck)));
    }
    return outputs;
}

bool isFirstDeckOutput(const AudioOutput& output) {
    return output.getType() == AudioPathType::Deck && output.getIndex() == 0;
}

} // namespace HardwareMixerProfile
