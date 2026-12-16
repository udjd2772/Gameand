#include "PianoUnisonTuning.h"
#include <algorithm>
#include <cmath>
namespace gameand::physics {
double PianoUnisonTuning::spreadCentsForNote(int midiNote) noexcept {
    const auto note=std::clamp(midiNote,21,108);
    if(note<=50) return 1.0;
    if(note<=89) return 1.0+static_cast<double>(note-50)/39.0;
    return 2.0+3.0*static_cast<double>(note-89)/19.0;
}
double PianoUnisonTuning::centsForString(int midiNote,int stringIndex,int stringCount) noexcept {
    if(stringCount<=1||stringIndex<0||stringIndex>=stringCount) return 0.0;
    const auto spread=spreadCentsForNote(midiNote);
    if(stringCount==2) return stringIndex==0?-0.5*spread:0.5*spread;
    if(stringCount==3) return (static_cast<double>(stringIndex)-1.0)*0.5*spread;
    return 0.0;
}
double PianoUnisonTuning::frequencyRatio(int midiNote,int stringIndex,int stringCount) noexcept {
    return std::exp2(centsForString(midiNote,stringIndex,stringCount)/1200.0);
}
} // namespace gameand::physics
