/////////////////////////////////////////////////////////////////////////////
// Name:        accidsfunctor.h
// Author:      Muaiyad H.
// Created:     2024
// Based on midifunctor.h by David Bauer and others.
/////////////////////////////////////////////////////////////////////////////

#pragma once
#include "functor.h"

namespace vrv {

/**
 * This class finds the state of accidentals throughout the entire piece
 */
class AccidsFunctor : public ConstFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    AccidsFunctor();
    virtual ~AccidsFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return true; }

    /*
     * Getter and setter for various properties
     */
    ///@{

    /*
     * Get the key signature changes throughout the piece.
     * The actual setting will be in VisitScoreDef and VisitNote
     */
    MapOfTimedAccidLists GetAccidMaps() { return m_accidMaps; }
    void SetAccidMaps(MapOfTimedAccidLists accidMaps) { m_accidMaps = accidMaps; }

    void SetLastKeySig(const KeySig *lastKeySig) { m_lastKeySig = lastKeySig; }

    void SetLastMapOfPitchAccid(MapOfOctavedPitchAccid lastMapOfPitchAccid) { m_lastMapOfPitchAccid = lastMapOfPitchAccid; }

    ///@}

    // Add two accidentals together and get result as a new accidental
    data_ACCIDENTAL_WRITTEN addAccids(const data_ACCIDENTAL_WRITTEN& lhs, const data_ACCIDENTAL_WRITTEN& rhs);

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitKeySig(const KeySig *keySig) override;
    FunctorCode VisitLayerElement(const LayerElement *layerElement) override;
    FunctorCode VisitMeasure(const Measure *measure) override;
    FunctorCode VisitNote(const Note *note) override;
    // FunctorCode VisitPedal(const Pedal *pedal) override;
    FunctorCode VisitScoreDef(const ScoreDef *scoreDef) override;
    FunctorCode VisitStaffDef(const StaffDef *staffDef) override;
    FunctorCode VisitVerse(const Verse *verse) override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    // The score time from the start of the music to the start of the current measure
    double m_totalTime;
    // The current staff number
    int m_staffN;
    // The semi tone transposition for the current track
    int m_transSemi;
    // The current tempo
    double m_currentTempo;
    // The last (non grace) note that was performed
    const Note *m_lastNote;
    // Deferred notes which start slightly later
    std::map<const Note *, double> m_deferredNotes;

    /*
     * Because of how this library is organized, this is the most convenient place to get
     * key signatures throughout the piece. a hack, but it works.
     */
    std::vector<std::pair<double, const Note *>> m_notesWithAccidentals;
    std::vector<std::pair<double, const KeySig *>> m_keySigChanges;

    MapOfOctavedPitchAccid m_lastMapOfPitchAccid;

    const KeySig *m_lastKeySig;

    MapOfTimedAccidLists m_accidMaps;

    // Times of new measures. Used to reset accidentals
    std::vector<double> m_measureTimes;

    // filled by chatgpt
    std::map<data_ACCIDENTAL_WRITTEN, int> m_accidentalEffects = {
    {ACCIDENTAL_WRITTEN_NONE, 0},  // Natural, no change
    {ACCIDENTAL_WRITTEN_s, 1},     // Sharp, increase 1 semitone
    {ACCIDENTAL_WRITTEN_f, -1},    // Flat, decrease 1 semitone
    {ACCIDENTAL_WRITTEN_ss, 2},    // Double sharp, increase 2 semitones
    {ACCIDENTAL_WRITTEN_ff, -2},   // Double flat, decrease 2 semitones
    {ACCIDENTAL_WRITTEN_n, 0},     // Natural, explicitly stated, no change
    {ACCIDENTAL_WRITTEN_xs, 3},    // Triple sharp (assuming), increase 3 semitones
    {ACCIDENTAL_WRITTEN_x, 2},     // Double sharp (alternative notation), increase 2 semitones
    {ACCIDENTAL_WRITTEN_nf, -1},   // Natural followed by flat (assuming), decrease 1 semitone
    {ACCIDENTAL_WRITTEN_ns, 1},    // Natural followed by sharp (assuming), increase 1 semitone
    // The following are somewhat arbitrary and for demonstration; real effects can vary
    {ACCIDENTAL_WRITTEN_su, 0},    // Assuming some form of natural or specific alteration not considered here
    {ACCIDENTAL_WRITTEN_sd, 0},    // Assuming some form of natural or specific alteration not considered here
    {ACCIDENTAL_WRITTEN_fu, -1},   // Flat with some form of specific alteration, keeping -1 for simplicity
    {ACCIDENTAL_WRITTEN_fd, -1},   // Flat with some form of specific alteration, keeping -1 for simplicity
    {ACCIDENTAL_WRITTEN_nu, 0},    // Assuming some form of natural
    {ACCIDENTAL_WRITTEN_nd, 0},    // Assuming some form of natural
    // For the following, without exact pitch adjustments, we'll assume placeholders:
    {ACCIDENTAL_WRITTEN_xu, 3},    // Example: Assuming extreme sharp alteration
    {ACCIDENTAL_WRITTEN_xd, -3},   // Example: Assuming extreme flat alteration
    {ACCIDENTAL_WRITTEN_ffu, -2},  // Double flat with alteration, keeping -2 for simplicity 
    {ACCIDENTAL_WRITTEN_ffd, -2},  // Double flat with alteration, keeping -2 for simplicity 
    // For quarter tones and specific notation, without a clear universal standard, placeholders will be used:
    {ACCIDENTAL_WRITTEN_1qf, -0.5},  // One quarter flat
    {ACCIDENTAL_WRITTEN_3qf, -1.5},  // Three quarters flat
    {ACCIDENTAL_WRITTEN_1qs, 0.5},   // One quarter sharp
    {ACCIDENTAL_WRITTEN_3qs, 1.5},   // Three quarters sharp
    // Special microtonal notations (assuming direct placeholders for demonstration):
    {ACCIDENTAL_WRITTEN_bms, 0},   // Assuming a specific microtonal notation
    {ACCIDENTAL_WRITTEN_kms, 0},   // Assuming a specific microtonal notation
    // Traditional specific notations, assuming placeholders again:
    {ACCIDENTAL_WRITTEN_bs, 1},    // Assuming sharp
    {ACCIDENTAL_WRITTEN_ks, 1},    // Assuming sharp
    {ACCIDENTAL_WRITTEN_kf, -1},   // Assuming flat
    {ACCIDENTAL_WRITTEN_bf, -1},   // Assuming flat
    // Microtonal flats and sharps assumed as already covered are not repeated.
    {ACCIDENTAL_WRITTEN_koron, -0.75},  // Assuming a specific microtonal flat alteration
    {ACCIDENTAL_WRITTEN_sori, 0.75},    // Assuming a specific microtonal sharp alteration
    };
    
};
} // namespace vrv