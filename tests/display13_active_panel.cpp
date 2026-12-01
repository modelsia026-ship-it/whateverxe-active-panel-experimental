#include "kern_display13_active_panel.hpp"
#include "kern_display13_fb_topology.hpp"
#include "firmware_panel_fixture.hpp"
#include <cassert>
#include <cstdio>
using namespace XELP;
using namespace AlderLakeN;
// Synthetic Intel-format children and source state; no machine firmware data.
static DisplayReadout source(unsigned port) {
 DisplayReadout r;r.status=ReadoutStatus::Complete;r.poweredPipes=1;r.activePipes=1;
 auto add=[&](uint32_t a,uint32_t v){r.registers[r.count++]={a,v};};
 add(0x60400,0x82000000|((port+1)<<27)|6);add(0x60540,0x80000300);
 add(0x64000+port*0x100,0x80000006);add(0x46140,(port+1)<<28);
 add(0x60404,0);add(0x78000,0);add(0x78004,0);add(0x60030,0x00100000);
 add(0x60034,0x00800000);add(0x60040,0x00100000);add(0x60044,0x00800000);
 return r;
}
int main(){
 PanelFixture::Input f;const unsigned a=78,b=a+39;
 PanelFixture::w16(f.vbt,a+2,0x1806);PanelFixture::w16(f.vbt,b,0x80);PanelFixture::w16(f.vbt,b+2,0x1806);
 f.vbt[b+16]=7;f.vbt[b+19]=0;f.vbt[b+25]=0x10;f.vbt[f.options]=2;f.vbt[f.options+1]=3;f.finish();
 const auto family=Family::AlderLakeP;auto current=VBT::parse(f.vbt.data(),f.vbt.size(),family,VBT::panelEDID(f.op.data(),f.op.size()));
 assert(current.valid()&&!current.panel.valid);
 auto run=[&](const DisplayReadout &boot){return Display13ActivePanel::resolve(current,boot,f.vbt.data(),f.vbt.size(),f.op.data(),f.op.size(),family);};
 for(unsigned ddi=0;ddi<2;++ddi){auto boot=source(ddi);assert(dpSource(boot,0,ddi,nullptr,true));auto selected=run(boot);assert(selected.panel.valid && selected.panel.ddi==ddi && selected.panel.type==ddi+2);auto w=VBT::display13Fixed(selected,0x7b,family);uint32_t trans=0;assert(value(boot,0x60400,trans));assert(Display13FBTopology::bootstrapDDI(w,true,1,1,trans,true)==ddi);}
 auto bad=source(0);bad.activePipes=0;assert(!run(bad).panel.valid);bad=source(0);bad.poweredPipes=0;assert(!run(bad).panel.valid);bad=source(0);bad.activePipes=3;assert(!run(bad).panel.valid);
 bad=source(0);bad.registers[0].value&=~(1U<<31);assert(!run(bad).panel.valid);bad=source(0);bad.registers[6].value=0x80008000;assert(!run(bad).panel.valid);
 auto truncated=Display13ActivePanel::resolve(current,source(0),f.vbt.data(),12,f.op.data(),f.op.size(),family);assert(!truncated.panel.valid);
 puts("PASS active panel resolves A and B, validates VBT profiles and rejects unsafe source states");
}
