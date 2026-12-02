#include "preferences/hardwaremixerprofile.h"

#include <gtest/gtest.h>

// DDJ-SZ Standalone: the routing AudioDeviceSettings writes for a controller
// with a hardware mixer (decks side by side, no Master output).

TEST(HardwareMixerProfileTest, FourDecksNeedEightChannels) {
    EXPECT_EQ(8, HardwareMixerProfile::channelsFor(HardwareMixerProfile::kDeckCount));
    // The DDJ-SZ has ten output channels.
    EXPECT_TRUE(HardwareMixerProfile::fits(10, 0));
    EXPECT_TRUE(HardwareMixerProfile::fits(10, 2));
    EXPECT_FALSE(HardwareMixerProfile::fits(10, 4));
    EXPECT_TRUE(HardwareMixerProfile::fits(8, 0));
    // A stereo or four-channel card cannot take four decks.
    EXPECT_FALSE(HardwareMixerProfile::fits(2, 0));
    EXPECT_FALSE(HardwareMixerProfile::fits(4, 0));
    // Two decks fit on four channels.
    EXPECT_TRUE(HardwareMixerProfile::fits(4, 0, 2));
    EXPECT_FALSE(HardwareMixerProfile::fits(10, 0, 0));
    EXPECT_FALSE(HardwareMixerProfile::fits(10, -2));
}

TEST(HardwareMixerProfileTest, DecksGoOutSideBySide) {
    const QList<AudioOutput> outputs = HardwareMixerProfile::deckOutputs(0);
    ASSERT_EQ(4, outputs.size());
    for (int deck = 0; deck < outputs.size(); ++deck) {
        const AudioOutput& output = outputs.at(deck);
        EXPECT_EQ(AudioPathType::Deck, output.getType());
        EXPECT_EQ(deck, output.getIndex());
        EXPECT_EQ(2 * deck, output.getChannelGroup().getChannelBase());
        EXPECT_EQ(2, output.getChannelGroup().getChannelCount().value());
    }
}

TEST(HardwareMixerProfileTest, ChannelBaseShiftsEveryDeck) {
    const QList<AudioOutput> outputs = HardwareMixerProfile::deckOutputs(2, 2);
    ASSERT_EQ(2, outputs.size());
    EXPECT_EQ(2, outputs.at(0).getChannelGroup().getChannelBase());
    EXPECT_EQ(4, outputs.at(1).getChannelGroup().getChannelBase());
}

TEST(HardwareMixerProfileTest, RejectsWhatNoSoundCardTakes) {
    EXPECT_TRUE(HardwareMixerProfile::deckOutputs(0, 0).isEmpty());
    EXPECT_TRUE(HardwareMixerProfile::deckOutputs(-2).isEmpty());
    EXPECT_TRUE(HardwareMixerProfile::deckOutputs(250).isEmpty());
}

TEST(HardwareMixerProfileTest, DeckOneAnchorsTheProfile) {
    const QList<AudioOutput> outputs = HardwareMixerProfile::deckOutputs(0);
    EXPECT_TRUE(HardwareMixerProfile::isFirstDeckOutput(outputs.at(0)));
    EXPECT_FALSE(HardwareMixerProfile::isFirstDeckOutput(outputs.at(1)));
    EXPECT_FALSE(HardwareMixerProfile::isFirstDeckOutput(AudioOutput(
            AudioPathType::Main, 0, mixxx::audio::ChannelCount::stereo(), 0)));
}

TEST(HardwareMixerProfileTest, OtherBusesMustStayOffTheDeckChannels) {
    // Decks on channels 1-8 of a ten-channel card: only 9-10 is free.
    EXPECT_TRUE(HardwareMixerProfile::overlaps(0, 8, 0, 2));
    EXPECT_TRUE(HardwareMixerProfile::overlaps(0, 8, 6, 2));
    EXPECT_FALSE(HardwareMixerProfile::overlaps(0, 8, 8, 2));
    // Two stereo pairs only collide on the same pair.
    EXPECT_TRUE(HardwareMixerProfile::overlaps(2, 2, 2, 2));
    EXPECT_FALSE(HardwareMixerProfile::overlaps(2, 2, 4, 2));
}
