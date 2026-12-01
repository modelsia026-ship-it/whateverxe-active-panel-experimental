// Resolve a firmware-panel ambiguity only from a qualified active boot link.
#ifndef KERN_DISPLAY13_ACTIVE_PANEL_HPP
#define KERN_DISPLAY13_ACTIVE_PANEL_HPP
#include "kern_alderlake_n.hpp"
#include "kern_display13_firmware.hpp"
namespace Display13ActivePanel {
inline XELP::VBT::Ports resolve(const XELP::VBT::Ports &current,const AlderLakeN::DisplayReadout &boot,
    const void *vbt,size_t vbtBytes,const void *op,size_t opBytes,XELP::Family family) {
    if(!current.valid() || current.panel.valid || !vbt || !op ||
       boot.status!=AlderLakeN::ReadoutStatus::Complete || boot.activePipes!=1 || !(boot.poweredPipes&1))return current;
    uint32_t trans=0;
    if(!AlderLakeN::value(boot,0x60400,trans))return current;
    const auto selector=(trans>>27)&15;
    const auto ddi=selector ? selector-1 : UINT32_MAX;
    if(ddi>=2 || !(current.present&(1U<<ddi)) || !current.port[ddi].internal() ||
       !current.port[ddi].dp() || !AlderLakeN::dpSource(boot,0,ddi,nullptr,true))return current;
    const auto identity=XELP::VBT::panelEDID(op,opBytes);
    const auto candidate=XELP::VBT::parse(vbt,vbtBytes,family,identity,ddi);
    if(!candidate.valid() || !candidate.panel.valid || candidate.panel.ddi!=ddi ||
       !XELP::PanelPower::nativePPS0(candidate,family,true))return current;
    const auto board=XELP::VBT::display13Fixed(candidate,Display13OutputWiring::Physical,family);
    if(!board.described() || !(board.panel&(1U<<ddi)))return current;
    return candidate;
}
}
#endif
