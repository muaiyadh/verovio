/////////////////////////////////////////////////////////////////////////////
// Name:        accidsfunctor.cpp
// Author:      Muaiyad H.
// Created:     2024
// Based on midifunctor.cpp by David Bauer and others.
/////////////////////////////////////////////////////////////////////////////

#include "accidsfunctor.h"

//----------------------------------------------------------------------------

#include "arpeg.h"
#include "beatrpt.h"
#include "btrem.h"
#include "featureextractor.h"
#include "ftrem.h"
#include "gracegrp.h"
#include "layer.h"
#include "multirest.h"
#include "pedal.h"
#include "rest.h"
#include "staff.h"
#include "syl.h"
#include "tabgrp.h"
#include "tempo.h"
#include "text.h"
#include "tie.h"
#include "timemap.h"
#include "tuplet.h"
#include "verse.h"
#include "vrv.h"

// Helper functions

template <typename Map>
bool map_compare(const Map& lhs, const Map& rhs) {
    if (lhs.size() != rhs.size()) return false;

    for (auto& [key, value] : lhs) {
        if (rhs.find(key) == rhs.end()) return false;
        if (rhs.at(key) != value) return false;
    }
    
    return true;
}

//----------------------------------------------------------------------------

namespace vrv {

data_ACCIDENTAL_WRITTEN AccidsFunctor::addAccids(const data_ACCIDENTAL_WRITTEN& lhs, const data_ACCIDENTAL_WRITTEN& rhs) {
    int effect1 = m_accidentalEffects[lhs];
    int effect2 = m_accidentalEffects[rhs];
    int sumEffect = effect1 + effect2;

    // If the new accidental is a natural, do NOT just add, but it overrides.
    if (effect2 == 0) {
        sumEffect = 0;
    }

    // Find the accidental with the matching effect
    for (auto& [key, value] : m_accidentalEffects) {
        if (value == sumEffect) {
            return key;
        }
    }
    return ACCIDENTAL_WRITTEN_NONE;
}


//----------------------------------------------------------------------------
// AccidsFunctor
//----------------------------------------------------------------------------

AccidsFunctor::AccidsFunctor() : ConstFunctor()
{
    m_totalTime = 0.0;
    m_staffN = 0;
    m_transSemi = 0;
    m_currentTempo = MIDI_TEMPO;
    m_lastNote = NULL;
    m_lastMapOfPitchAccid.clear();
}

FunctorCode AccidsFunctor::VisitKeySig(const KeySig *keySig)
{
    if (keySig && keySig->HasSig()) {
        printf("[accidsfunctor.cpp] keySig->GetFifthsInt(): %d. Time: %f\n", keySig->GetFifthsInt(), m_totalTime);

        m_lastMapOfPitchAccid.clear();
        keySig->FillMap(m_lastMapOfPitchAccid);
        m_accidMaps[m_totalTime] = m_lastMapOfPitchAccid;
        m_lastKeySig = keySig;
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode AccidsFunctor::VisitLayerElement(const LayerElement *layerElement)
{
    if (layerElement->IsScoreDefElement()) return FUNCTOR_SIBLINGS;

    // Only resolve simple sameas links to avoid infinite recursion
    const LayerElement *sameas = dynamic_cast<const LayerElement *>(layerElement->GetSameasLink());
    if (sameas && !sameas->HasSameasLink()) {
        sameas->Process(*this);
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode AccidsFunctor::VisitMeasure(const Measure *measure)
{
    // Here we need to update the m_totalTime from the starting time of the measure.
    m_totalTime = measure->GetLastTimeOffset();
    
    m_lastMapOfPitchAccid.clear();
    if (m_lastKeySig != nullptr) {
        m_lastKeySig->FillMap(m_lastMapOfPitchAccid);
    }
    m_accidMaps[m_totalTime] = m_lastMapOfPitchAccid;

    return FUNCTOR_CONTINUE;
}

FunctorCode AccidsFunctor::VisitNote(const Note *note)
{
    // Skip linked notes
    if (note->HasSameasLink()) {
        return FUNCTOR_SIBLINGS;
    }

    // If the note is a secondary tied note, then ignore it
    // if (note->GetScoreTimeTiedDuration() < 0.0) {
    //     return FUNCTOR_SIBLINGS;
    // }

    double startTime = m_totalTime + note->GetScoreTimeOnset();

    // const char* AccidName[] = { "NONE", "s", "f", "ss", "x", "ff", "xs", "sx", "ts", "tf", "n", "nf", "ns", "su", "sd", "fu", "fd", "nu", "nd", "xu", "xd", "ffu", "ffd", "1qf", "3qf", "1qs", "3qs", "bms", "kms", "bs", "ks", "kf", "bf", "kmf", "bmf", "koron", "sori", "MAX" };
    // const char* PnameName[] = { "none", "c", "d", "e", "f", "g", "a", "b" };
    // printf("[accidsfunctor.cpp] Note: %s\tWritten Accidental: %s\n", PnameName[note->GetPname()], AccidName[note->GetWrittenAccidental()]);
    
    // Ignore notes without written accidentals
    if (note->GetWrittenAccidental() != ACCIDENTAL_WRITTEN_NONE) {
        const int octavedPitch = note->GetPname() + note->GetOct() * 7;
        // If pitch is already in map, add accidental to it (literally +=)
        if (m_lastMapOfPitchAccid.find(octavedPitch) != m_lastMapOfPitchAccid.end()) {
            // printf("The note's pitch already changed before!\n Some info: %d, %d, %f\n", note->GetPname(), note->GetOct(), startTime);
            m_lastMapOfPitchAccid[octavedPitch] = addAccids(m_lastMapOfPitchAccid[octavedPitch], note->GetWrittenAccidental());
        } else {
            m_lastMapOfPitchAccid[octavedPitch] = note->GetWrittenAccidental();
        }

        // Only add the map to the accidMaps if the map has changed
        if (!map_compare(m_accidMaps.rbegin()->second, m_lastMapOfPitchAccid)) {
            m_accidMaps[startTime] = m_lastMapOfPitchAccid;
        }
        // printf("Found note at time: %f\n", startTime);
    }

    return FUNCTOR_CONTINUE;
}

// FunctorCode AccidsFunctor::VisitPedal(const Pedal *pedal)
// {
//     // TODO: fill function with useful stuff if necessary
//     if (!pedal->HasDir()) return FUNCTOR_CONTINUE;

//     double pedalTime = pedal->GetStart()->GetAlignment()->GetTime() * DURATION_4 / DUR_MAX;
//     double startTime = m_totalTime + pedalTime;

//     // todo: check pedal @func to switch between sustain/soften/damper pedals?
//     switch (pedal->GetDir()) {
//         case pedalLog_DIR_down:
//             break;
//         case pedalLog_DIR_up:
//             break;
//         case pedalLog_DIR_bounce:
//             break;
//         default: return FUNCTOR_CONTINUE;
//     }

//     return FUNCTOR_CONTINUE;
// }

FunctorCode AccidsFunctor::VisitScoreDef(const ScoreDef *scoreDef)
{
    // double totalTime = m_totalTime;
    // // check next measure for the time offset
    // const Object *parent = scoreDef->GetParent();
    // if (parent && (parent->GetLast() != scoreDef)) {
    //     const Object *next = parent->GetNext(scoreDef);
    //     if (next && next->Is(MEASURE)) {
    //         const Measure *nextMeasure = vrv_cast<const Measure *>(next);
    //         totalTime = nextMeasure->GetLastTimeOffset();
    //     }
    // }

    // // set MIDI key signature
    // if (scoreDef->HasKeySigInfo()) {
    //     const KeySig *keySig = vrv_cast<const KeySig *>(scoreDef->GetKeySig());
    //     if (keySig && keySig->HasSig()) {
    //         printf("[accidsfunctor.cpp] keySig->GetFifthsInt(): %d\n", keySig->GetFifthsInt());

    //         m_lastMapOfPitchAccid.clear();
    //         keySig->FillMap(m_lastMapOfPitchAccid);
    //         m_accidMaps[totalTime] = m_lastMapOfPitchAccid;
    //         m_lastKeySig = keySig;
    //     }
    // }
    // // it doesn't catch deeper than 1 level key signature, so search max depth too.
    // else if (scoreDef->HasKeySigInfo(UNLIMITED_DEPTH)) {
    //     // printf("[accidsfunctor.cpp] Cannot find by depth 1. Checking max depth.\n");
    //     const KeySig *keySig = vrv_cast<const KeySig *>(scoreDef->GetKeySig());
    //     if (keySig && keySig->HasSig()) {
    //         printf("[accidsfunctor.cpp] keySig->GetFifthsInt(): %d\n", keySig->GetFifthsInt());

    //         m_lastMapOfPitchAccid.clear();
    //         keySig->FillMap(m_lastMapOfPitchAccid);
    //         m_accidMaps[totalTime] = m_lastMapOfPitchAccid;
    //         m_lastKeySig = keySig;
    //     }
    // }


    // // set MIDI time signature
    // if (scoreDef->HasMeterSigInfo()) {
    //     const MeterSig *meterSig = vrv_cast<const MeterSig *>(scoreDef->GetMeterSig());
    //     if (meterSig && meterSig->HasCount() && meterSig->HasUnit()) {
    //         m_midiFile->addTimeSignature(m_midiTrack, currentTick, meterSig->GetTotalCount(), meterSig->GetUnit());
    //     }
    // }

    return FUNCTOR_CONTINUE;
}

FunctorCode AccidsFunctor::VisitStaffDef(const StaffDef *staffDef)
{
    if (staffDef->GetN() == m_staffN) {
        // Update the semitone transposition
        if (staffDef->HasTransSemi()) m_transSemi = staffDef->GetTransSemi();
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode AccidsFunctor::VisitVerse(const Verse *verse)
{
    const LayerElement *parent = vrv_cast<const Note *>(verse->GetFirstAncestor(NOTE));
    if (!parent) parent = vrv_cast<const Chord *>(verse->GetFirstAncestor(CHORD));
    assert(parent);

    const Verse *previousVerse = vrv_cast<const Verse *>(parent->GetPrevious(verse, VERSE));

    if (previousVerse) return FUNCTOR_SIBLINGS;

    return FUNCTOR_CONTINUE;
}

} // namespace vrv
