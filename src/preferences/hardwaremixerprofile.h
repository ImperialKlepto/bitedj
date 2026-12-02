#pragma once

#include <QList>

#include "soundio/soundmanagerutil.h"

/// DDJ-SZ Standalone: audio routing for a controller with a hardware mixer.
///
/// Such a controller mixes in hardware: every deck arrives on its own stereo
/// pair of the sound card and the controller's faders, EQs and crossfader do
/// the rest, so there is no Master output on the computer. The profile is the
/// decks' outputs side by side on one device, deck 1 on the first pair
/// (channels 1-2, 3-4, 5-6, 7-8 for four decks). What a deck output carries is
/// the deck after its volume fader, crossfader and effects (EngineMixer mixes
/// the decks in place), so a mapping for such a controller keeps the software
/// faders open; samplers and the preview deck are only on Master / Headphones
/// and stay silent.
///
/// AudioDeviceSettings offers the profile on its Master row and stores it in
/// soundconfig.xml as plain deck outputs. Everything here is free of
/// SoundManager so it can be unit tested.
namespace HardwareMixerProfile {

/// Decks the profile routes.
constexpr int kDeckCount = 4;

/// Output channels the profile needs on the device for deckCount decks.
constexpr int channelsFor(int deckCount) {
    return 2 * deckCount;
}

/// True when a device with this many output channels has room for deckCount
/// decks starting at channelBase.
bool fits(int deviceOutputChannels, int channelBase, int deckCount = kDeckCount);

/// The deck outputs of the profile, deck 1 first, each a stereo pair above the
/// previous one. Empty for arguments no sound card can take.
QList<AudioOutput> deckOutputs(int channelBase, int deckCount = kDeckCount);

/// True for the output that anchors the profile in a sound configuration:
/// deck 1's. Its channel base is the profile's.
bool isFirstDeckOutput(const AudioOutput& output);

/// True when the channel ranges [baseA, baseA + countA) and
/// [baseB, baseB + countB) share a channel.
constexpr bool overlaps(int baseA, int countA, int baseB, int countB) {
    return baseA < baseB + countB && baseB < baseA + countA;
}

} // namespace HardwareMixerProfile
