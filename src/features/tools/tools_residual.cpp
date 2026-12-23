// Lane 4 residual logic — see tools_residual.h. Original
// implementations of documented behavior; no upstream code copied
// (upstream sources are not vendored in this repo — PROVENANCE.md).
#include "tools_residual.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "ctf_crypto.h"
#include "ctf_hashes.h"
#include "tools_mesh_bus.h"  // crc16_ccitt
namespace ctf {
namespace {
std::string trim(const std::string& s){ std::size_t a=0; while(a<s.size()&&(s[a]==' '||s[a]=='\t'||s[a]=='\r'||s[a]=='\n'))++a; std::size_t b=s.size(); while(b>a&&(s[b-1]==' '||s[b-1]=='\t'||s[b-1]=='\r'||s[b-1]=='\n'))--b; return s.substr(a,b-a); }
std::string lower(std::string s){ for(char&c:s) if(c>='A'&&c<='Z') c=char(c-'A'+'a'); return s; }
bool starts(const std::string& s,const std::string& p){ return s.rfind(p,0)==0; }
uint32_t xorshift(uint32_t& s){ s^=s<<13; s^=s>>17; s^=s<<5; return s; }
std::string hex_of(const uint8_t* d,std::size_t n){ const char* h="0123456789abcdef"; std::string o; for(std::size_t i=0;i<n;++i){o+=h[d[i]>>4];o+=h[d[i]&15];} return o; }
} // namespace

HunterVerdict badusb_hunter_assess(const UsbDeviceDesc& d){
  HunterVerdict v; bool hid_kb=false, hid_mouse=false, storage=false, composite=false; int ifaces=int(d.interfaces.size());
  for(auto& i:d.interfaces){ if(i.cls==3&&i.sub==1&&i.proto==1) hid_kb=true; if(i.cls==3&&i.proto==2) hid_mouse=true; if(i.cls==8) storage=true; }
  composite = ifaces>1;
  if(hid_kb){ v.score+=40; v.reasons.push_back("HID keyboard boot interface present"); }
  if(hid_kb&&storage){ v.score+=35; v.reasons.push_back("keyboard + mass storage composite (classic BadUSB shape)"); }
  if(composite&&!storage&&!hid_kb) { v.score+=10; v.reasons.push_back("composite device, no keyboard/storage"); }
  if(!d.has_serial){ v.score+=15; v.reasons.push_back("no serial string descriptor"); }
  if(d.vid==0x05ac||d.vid==0x046d||d.vid==0x045e) { v.score-=20; v.reasons.push_back("known mainstream vendor VID"); }
  if(v.score<0) v.score=0;
  v.level = v.score>=60?"DANGEROUS":(v.score>=30?"SUSPICIOUS":"LOW RISK");
  if(v.reasons.empty()) v.reasons.push_back("no risk indicators");
  return v;
}
bool ducky_parse(const std::string& script, std::vector<DuckyAction>& out, std::string& err){
  out.clear(); std::size_t pos=0;
  while(pos<=script.size()){ std::size_t nl=script.find('\n',pos); std::string line=trim(script.substr(pos, nl==std::string::npos?std::string::npos:nl-pos)); pos=(nl==std::string::npos?script.size()+1:nl+1);
    if(line.empty()||starts(line,"REM")) continue;
    if(starts(line,"STRING ")){ out.push_back({"type",line.substr(7),0}); }
    else if(starts(line,"DELAY ")){ out.push_back({"delay","",uint32_t(std::strtoul(line.c_str()+6,nullptr,10))}); }
    else if(line=="ENTER"||line=="GUI"||line=="CTRL-ALT-DELETE"||starts(line,"GUI ")||starts(line,"ALT ")||starts(line,"CTRL ")){ out.push_back({"key",line,0}); }
    else if(line=="MOUSE_MOVE"||starts(line,"MOUSE ")){ out.push_back({"mouse",line,0}); }
    else { err="unknown ducky command: "+line; return false; } }
  return true;
}
bool ducky_identity_valid(const DuckyIdentity& id, std::string& err){
  if(id.vid==0||id.pid==0){ err="VID/PID must be non-zero"; return false; }
  if(id.manufacturer.empty()||id.product.empty()){ err="manufacturer/product required"; return false; }
  if(id.layout!="US"&&id.layout!="DE"&&id.layout!="GB"&&id.layout!="ES"){ err="unsupported layout"; return false; }
  return true;
}
std::vector<std::pair<int,int>> jiggler_pattern(uint32_t seed,int steps){ std::vector<std::pair<int,int>> o; uint32_t s=seed?seed:1; for(int i=0;i<steps;++i){ int dx=int(xorshift(s)%9)-4, dy=int(xorshift(s)%9)-4; o.push_back({dx,dy}); } return o; }

std::string printer_classify(const PrinterService& p){
  if(p.port==631||p.type.find("ipp")!=std::string::npos) return "IPP / AirPrint printer";
  if(p.port==9100) return "raw JetDirect (9100) printer";
  if(p.port==515) return "LPD printer";
  if(p.port==80||p.port==443) return "web-managed printer";
  return "unknown print service";
}
std::vector<std::string> printer_risk_flags(const PrinterService& p){ std::vector<std::string> f; if(p.port==9100) f.push_back("raw 9100 accepts unauthenticated print jobs"); if(p.port==80) f.push_back("plain-HTTP admin page"); if(f.empty()) f.push_back("no known risk flags"); return f; }

std::string serial_cli_execute(SerialCliState& st, const std::string& line){
  std::string c=trim(line);
  if(c=="help") return "commands: help, info, dump_session live|prev, headless on|off";
  if(c=="info") return "Capture The Flag serial CLI (M183) - text interface, same commands as headless mode";
  if(c=="dump_session live"||c=="dump_session prev"){
    const auto& src = (c=="dump_session live")?st.live_log:st.prev_log; std::string o="--- session ("+std::string(c=="dump_session live"?"live":"prev")+") ---\n"; for(auto& l:src) o+=l+"\n"; o+="--- end ---"; return o; }
  if(c=="headless on"){ st.headless=true; return "headless on: display commands disabled, serial only"; }
  if(c=="headless off"){ st.headless=false; return "headless off"; }
  if(starts(c,"echo ")) return c.substr(5);
  return "unknown command (try: help)";
}
std::string companion_parse_summary(const std::string& j){
  auto field=[&](const std::string& k)->std::string{ std::string n="\""+k+"\""; auto p=j.find(n); if(p==std::string::npos) return ""; p=j.find(':',p+n.size()); if(p==std::string::npos) return ""; ++p; while(p<j.size()&&(j[p]==' '||j[p]=='"'))++p; std::size_t e=p; while(e<j.size()&&j[e]!='"'&&j[e]!=','&&j[e]!='}')++e; return j.substr(p,e-p); };
  std::string dev=field("device"), kind=field("kind"); if(dev.empty()&&kind.empty()) return "";
  return "companion: "+(kind.empty()?"reading":kind)+" from "+(dev.empty()?"peer":dev);
}
std::string clock_format_12h(int h,int m,int s){ int hh=h%12; if(hh==0) hh=12; char b[32]; std::snprintf(b,sizeof(b),"%d:%02d:%02d %s",hh,m,s,(h%24)<12?"AM":"PM"); return b; }
void FocusTimer::tick(uint32_t s){ if(done) return; elapsed_s+=s; uint32_t target=resting?rest_s:focus_s; if(elapsed_s>=target){ if(!resting){ resting=true; elapsed_s=0; } else done=true; } }
void DrawCanvas::add(int x,int y){ pts.push_back({x,y}); }
bool DrawCanvas::undo(){ if(pts.empty()) return false; pts.pop_back(); return true; }
void DrawCanvas::clear(){ pts.clear(); }
int DrawCanvas::width() const { if(pts.empty()) return 0; int a=pts[0].first,b=a; for(auto&p:pts){a=std::min(a,p.first);b=std::max(b,p.first);} return b-a; }
int DrawCanvas::height() const { if(pts.empty()) return 0; int a=pts[0].second,b=a; for(auto&p:pts){a=std::min(a,p.second);b=std::max(b,p.second);} return b-a; }

CarReport car_mode_analyze(const std::vector<CanFrame>& frames, const std::vector<uint32_t>& known){
  CarReport r; r.frames=int(frames.size()); std::vector<uint32_t> seen;
  for(auto& f:frames){ bool k=false; for(auto id:known) if(id==f.id) k=true; bool s=false; for(auto id:seen) if(id==f.id) s=true; if(!s) seen.push_back(f.id); if(!k&&!s) {} if(!k) {} (void)k; }
  int unknown=0; for(auto id:seen){ bool k=false; for(auto kid:known) if(kid==id) k=true; if(!k) ++unknown; } r.unknown_ids=unknown;
  if(frames.size()>1){ double span=(frames.back().ts_ms-frames.front().ts_ms)/1000.0; if(span>0) r.chatter_per_s=frames.size()/span; }
  // KARR (M93): passive verdict on alarm-like periodic short frames from an unknown module.
  int periodic_unknown=0; for(auto& f:frames){ bool k=false; for(auto kid:known) if(kid==f.id) k=true; if(!k&&f.len<=4) ++periodic_unknown; }
  r.karr_score = unknown*20 + (periodic_unknown>=10?40:periodic_unknown*2) + (r.chatter_per_s>20?20:0); if(r.karr_score>100) r.karr_score=100;
  r.karr_verdict = r.karr_score>=60?"KARR: likely aftermarket alarm/telematics module - passive only, nothing transmitted":(r.karr_score>=25?"KARR: unknown module chatter - keep listening":"KARR: bus matches known modules");
  return r;
}
std::vector<uint8_t> mesh_packet_encode(const MeshPacket& p){ std::vector<uint8_t> o; auto put32=[&](uint32_t v){for(int i=0;i<4;++i)o.push_back(uint8_t(v>>(8*i)));}; o.push_back('M');o.push_back('P'); put32(p.to); put32(p.from); o.push_back(p.channel); o.push_back(p.want_ack?1:0); o.push_back(uint8_t(p.payload.size())); for(char c:p.payload)o.push_back(uint8_t(c)); uint16_t crc=crc16_ccitt(o.data(),o.size()); o.push_back(uint8_t(crc&0xff)); o.push_back(uint8_t(crc>>8)); return o; }
bool mesh_packet_decode(const uint8_t* d,std::size_t n,MeshPacket& out){ if(n<15||d[0]!='M'||d[1]!='P') return false; uint16_t want=crc16_ccitt(d,n-2); uint16_t got=uint16_t(d[n-2])|(uint16_t(d[n-1])<<8); if(want!=got) return false; auto get32=[&](std::size_t at){return uint32_t(d[at])|(uint32_t(d[at+1])<<8)|(uint32_t(d[at+2])<<16)|(uint32_t(d[at+3])<<24);}; out.to=get32(2); out.from=get32(6); out.channel=d[10]; out.want_ack=d[11]!=0; uint8_t len=d[12]; if(13+len+2!=n) return false; out.payload.assign(reinterpret_cast<const char*>(d+13),len); return true; }
bool meshcore_advert_parse(const std::string& text, MeshContact& out){ // name|pubkeyhex|lat|lon
  std::vector<std::string> f; std::string cur; for(char c:text){ if(c=='|'){f.push_back(cur);cur.clear();} else cur+=c; } f.push_back(cur); if(f.size()!=4) return false; if(f[1].size()!=64) return false; out.name=f[0]; out.pubkey_hex=f[1]; out.lat=std::strtod(f[2].c_str(),nullptr); out.lon=std::strtod(f[3].c_str(),nullptr); return true; }
namespace { std::string keystream(const std::string& secret,std::size_t n){ std::string o; uint32_t ctr=0; while(o.size()<n){ uint8_t h[32]; std::string in=secret+":"+std::to_string(ctr++); sha256(reinterpret_cast<const uint8_t*>(in.data()),in.size(),h); o.append(reinterpret_cast<char*>(h),32);} o.resize(n); return o; } }
std::string meshcore_dm_seal(const std::string& secret,const std::string& pt){ std::string ks=keystream(secret,pt.size()); std::string o=pt; for(std::size_t i=0;i<o.size();++i) o[i]=char(uint8_t(o[i])^uint8_t(ks[i])); return "MC1:"+hex_of(reinterpret_cast<const uint8_t*>(o.data()),o.size()); }
bool meshcore_dm_open(const std::string& secret,const std::string& sealed,std::string& out){ if(!starts(sealed,"MC1:")) return false; std::string hx=sealed.substr(4); if(hx.size()%2) return false; std::string raw; for(std::size_t i=0;i<hx.size();i+=2){ unsigned v=0; if(std::sscanf(hx.c_str()+i,"%2x",&v)!=1) return false; raw+=char(v);} std::string ks=keystream(secret,raw.size()); out=raw; for(std::size_t i=0;i<out.size();++i) out[i]=char(uint8_t(out[i])^uint8_t(ks[i])); return true; }

WebResponse webui_route(const std::string& method,const std::string& path,bool mirroring){
  if(method!="GET") return {405,"text/plain","method not allowed"};
  if(path=="/") return {200,"text/html","<h1>Capture The Flag WebUI</h1><p>M253 serving layer. Screen mirroring: "+std::string(mirroring?"on (M369)":"off")+"</p>"};
  if(path=="/api/status") return {200,"application/json","{\"app\":\"ctf\",\"webui\":\"M253\",\"mirroring\":" + std::string(mirroring?"true":"false")+"}"};
  if(path=="/files") return {200,"text/html","<h1>Files</h1><p>SD file management over WebUI (M253, winner of convergent class 9 with M181).</p>"};
  return {404,"text/plain","not found"};
}
void headless_enter(HeadlessState& s){ s.enabled=true; s.display_on=false; }
void headless_wake(HeadlessState& s,const std::string& why){ s.enabled=false; s.display_on=true; s.last_wake=why; }
std::string flipper_frame(const std::string& cmd,const std::string& payload){ return "FLIP:"+cmd+":"+payload+"\n"; }
bool flipper_parse(const std::string& line,std::string& cmd,std::string& payload){ if(!starts(line,"FLIP:")) return false; auto p=line.find(':',5); if(p==std::string::npos) return false; cmd=line.substr(5,p-5); payload=trim(line.substr(p+1)); return true; }
void Ghostchi::tick_hours(int h){ hunger=std::max(0,hunger-4*h); happy=std::max(0,happy-3*h); energy=std::max(0,energy-2*h); xp+=h; if(xp>=100){ xp-=100; } }
void Ghostchi::feed(){ hunger=std::min(100,hunger+25); happy=std::min(100,happy+5); }
void Ghostchi::play(){ happy=std::min(100,happy+20); energy=std::max(0,energy-10); }
std::string Ghostchi::face() const { if(hunger<30) return "(>_<) hungry"; if(happy<30) return "(-_-) bored"; if(energy<20) return "(u_u) sleepy"; return "(^_^) content"; }
std::string Ghostchi::greet(const std::string& visitor){ happy=std::min(100,happy+10); return "Ghostchi greets "+visitor+" (M474 visitor interop)"; }
void Ghostchi::observe_peers(int peers){ happy=std::min(100,happy+std::min(peers,5)*2); } // M210 peer-presence mood

std::string morse_encode(const std::string& text){ static const char* L[26]={".-","-...","-.-.","-..",".","..-.","--.","....","..",".---","-.-",".-..","--","-.","---",".--.","--.-",".-.","...","-","..-","...-",".--","-..-","-.--","--.."}; static const char* D[10]={"-----",".----","..---","...--","....-",".....","-....","--...","---..","----."}; std::string o; for(char ch:text){ char c=ch; if(c>='a'&&c<='z') c=char(c-'a'+'A'); if(c>='A'&&c<='Z'){ if(!o.empty())o+=" "; o+=L[c-'A']; } else if(c>='0'&&c<='9'){ if(!o.empty())o+=" "; o+=D[c-'0']; } else if(c==' '){ o+=" / "; } } return o; }
namespace { struct Calc{ const char* p; bool ok=true; double expr(){ double v=term(); while(*p=='+'||*p=='-'){ char op=*p++; double r=term(); v=(op=='+')?v+r:v-r; } return v; } double term(){ double v=factor(); while(*p=='*'||*p=='/'){ char op=*p++; double r=factor(); if(op=='/'&&r==0) ok=false; v=(op=='*')?v*r:(r==0?0:v/r); } return v; } double factor(){ if(*p=='('){ ++p; double v=expr(); if(*p==')')++p; else ok=false; return v; } if(*p=='-'){ ++p; return -factor(); } char* e=nullptr; double v=std::strtod(p,&e); if(e==p) ok=false; p=e; return v; } }; }
bool calc_eval(const std::string& expr,double& out){ Calc c{expr.c_str()}; double v=c.expr(); while(*c.p==' ')++c.p; if(!c.ok||*c.p!=0) return false; out=v; return true; }
int dice_roll(uint32_t seed,int sides){ uint32_t s=seed?seed:1; return int(xorshift(s)%uint32_t(sides))+1; }
std::string eight_ball(uint32_t seed){ static const char* A[]={"Yes","No","Ask again","Definitely","Doubtful","Signs point to yes"}; uint32_t s=seed?seed:7; return A[xorshift(s)%6]; }
std::string qr_payload_pix(const std::string& key,const std::string& name,double amount){ char b[256]; std::snprintf(b,sizeof(b),"PIX|key=%s|name=%s|amount=%.2f",key.c_str(),name.c_str(),amount); return b; } // payload string for the M249 generator; QR rendering is the screen's job
double compass_heading_deg(double mx,double my){ double h=std::atan2(my,mx)*180.0/3.141592653589793; if(h<0)h+=360; return h; }
void accel_tilt_deg(double ax,double ay,double az,double& pitch,double& roll){ (void)ax; pitch=std::atan2(-ay,std::sqrt(0+az*az))*0; // placeholder replaced below
  pitch=std::atan2(ay,std::sqrt(ax*ax+az*az))*180.0/3.141592653589793; roll=std::atan2(-ax,az)*180.0/3.141592653589793; }
std::string env_comfort(double t,double h){ if(t>=20&&t<=26&&h>=30&&h<=60) return "comfortable"; if(t>30) return "hot"; if(t<15) return "cold"; if(h>70) return "humid"; return "dry"; }
bool salty_deep_parse(const uint8_t* d,std::size_t n,int& battery,int& command){ if(n<4||d[0]!=0x5D) return false; battery=d[2]; command=d[3]; return true; }

bool sub_parse(const std::string& text,SubFile& out){ bool f=false,p=false; std::size_t pos=0; while(pos<=text.size()){ std::size_t nl=text.find('\n',pos); std::string line=trim(text.substr(pos,nl==std::string::npos?std::string::npos:nl-pos)); pos=(nl==std::string::npos?text.size()+1:nl+1); auto kv=[&](const char* k,std::string& v){ if(starts(line,k)){ v=trim(line.substr(std::strlen(k))); return true;} return false; }; std::string v; if(kv("Frequency:",v)){ out.frequency=uint32_t(std::strtoul(v.c_str(),nullptr,10)); f=true; } else if(kv("Protocol:",v)) out.protocol=v; else if(kv("Bit:",v)) out.bit=std::atoi(v.c_str()); else if(kv("TE:",v)) out.te=std::atoi(v.c_str()); else if(kv("Key:",v)){ out.key_hex=v; p=true; } }
  return f&&p; }
std::string sub_write(const SubFile& s){ char b[512]; std::snprintf(b,sizeof(b),"Filetype: Flipper SubGhz Key File\nVersion: 1\nFrequency: %u\nPreset: FuriHalSubGhzPresetOok650Async\nProtocol: %s\nBit: %d\nKey: %s\nTE: %d\n",s.frequency,s.protocol.c_str(),s.bit,s.key_hex.c_str(),s.te); return b; }
std::string hashcat22000_pmkid(const std::string& pmkid,const std::string& mac_ap,const std::string& mac_sta,const std::string& essid){ std::string eh; for(char c:essid){ char buf[3]; std::snprintf(buf,sizeof(buf),"%02x",uint8_t(c)); eh+=buf; } auto clean=[](std::string s){ std::string o; for(char c:s) if(c!=':'&&c!='-') o+=lower(std::string(1,c))[0]; return o; }; return "WPA*01*"+lower(pmkid)+"*"+clean(mac_ap)+"*"+clean(mac_sta)+"*"+eh+"***"; }
bool pcap_check(const uint8_t* d,std::size_t n,uint32_t& lt,uint32_t& pkts){ if(n<24) return false; uint32_t magic=uint32_t(d[0])|(uint32_t(d[1])<<8)|(uint32_t(d[2])<<16)|(uint32_t(d[3])<<24); if(magic!=0xa1b2c3d4&&magic!=0xd4c3b2a1) return false; lt=uint32_t(d[20])|(uint32_t(d[21])<<8)|(uint32_t(d[22])<<16)|(uint32_t(d[23])<<24); pkts=0; std::size_t off=24; while(off+16<=n){ uint32_t incl=uint32_t(d[off+8])|(uint32_t(d[off+9])<<8)|(uint32_t(d[off+10])<<16)|(uint32_t(d[off+11])<<24); if(off+16+incl>n) break; off+=16+incl; ++pkts; } return true; }

uint64_t mbtiles_key(uint8_t z,uint32_t x,uint32_t y){ uint32_t tms_y=((1u<<z)-1)-y; return (uint64_t(z)<<56)|(uint64_t(x)<<28)|tms_y; }
bool tracked_obs_accept(const TrackObs& o){ return o.hdop<=5.0&&o.sats>=4&&o.lat!=0&&o.lon!=0; }
std::string tracked_recurrence_label(const std::vector<TrackObs>& obs,const std::string& id){ std::vector<const TrackObs*> mine; for(auto&o:obs) if(o.identity==id&&tracked_obs_accept(o)) mine.push_back(&o); if(mine.size()<2) return "single_location"; for(std::size_t i=1;i<mine.size();++i){ double d=std::sqrt(std::pow((mine[i]->lat-mine[0]->lat)*111000,2)+std::pow((mine[i]->lon-mine[0]->lon)*111000,2)); if(d>500) return "recurring_across_locations"; } return "single_location"; }
namespace { std::string tile_path(uint8_t z,uint32_t x,uint32_t y){ char b[64]; std::snprintf(b,sizeof(b),"/maps/%u_%u_%u.tile",z,x,y); return b; } }
bool map_cache_put(Storage& st,uint8_t z,uint32_t x,uint32_t y,const std::vector<uint8_t>& tile){ return verified_write(st,tile_path(z,x,y),tile.data(),tile.size())==StorageProblem::kNone; }
bool map_cache_get(Storage& st,uint8_t z,uint32_t x,uint32_t y,std::vector<uint8_t>& out){ return st.read_file(tile_path(z,x,y),out); }
uint32_t upload_chunks(uint64_t bytes){ return uint32_t((bytes+1048575)/1048576); }
uint32_t upload_retry_delay_s(uint32_t attempt){ uint32_t d=5; for(uint32_t i=0;i<attempt&&d<300;++i) d*=2; return d>300?300:d; }
bool mp3_frame_info(const uint8_t* d,std::size_t n,int& br,int& sr,std::size_t& skip){ skip=0; if(n>=10&&d[0]=='I'&&d[1]=='D'&&d[2]=='3'){ skip=10+((d[6]&0x7f)<<21|(d[7]&0x7f)<<14|(d[8]&0x7f)<<7|(d[9]&0x7f)); } if(skip+4>n) return false; const uint8_t* h=d+skip; if(h[0]!=0xFF||(h[1]&0xE0)!=0xE0) return false; static const int BR[16]={0,32,40,48,56,64,80,96,112,128,160,192,224,256,320,0}; static const int SR[4]={44100,48000,32000,0}; br=BR[(h[2]>>4)&15]; sr=SR[(h[2]>>2)&3]; return br>0&&sr>0; }
bool app_manifest_parse(const std::string& text,AppManifest& out,std::string& err){ out=AppManifest{}; std::size_t pos=0; while(pos<=text.size()){ std::size_t nl=text.find('\n',pos); std::string line=trim(text.substr(pos,nl==std::string::npos?std::string::npos:nl-pos)); pos=(nl==std::string::npos?text.size()+1:nl+1); if(line.empty()||line[0]=='#') continue; auto eq=line.find('='); if(eq==std::string::npos){ err="manifest line without '=': "+line; return false; } std::string k=trim(line.substr(0,eq)), v=trim(line.substr(eq+1)); if(k=="name")out.name=v; else if(k=="version")out.version=v; else if(k=="author")out.author=v; else if(k=="entry")out.entry=v; else if(k=="sdk")out.sdk=std::atoi(v.c_str()); }
  if(out.name.empty()){ err="manifest missing name"; return false; } if(out.entry.empty()){ err="manifest missing entry"; return false; } return true; }
std::string llm_sse_extract(const std::string& chunk){ std::string o; std::size_t pos=0; while((pos=chunk.find("\"content\":\"",pos))!=std::string::npos){ pos+=11; std::size_t e=chunk.find('"',pos); if(e==std::string::npos) break; o+=chunk.substr(pos,e-pos); pos=e; } return o; }
int theater_frame_at(uint32_t t,int frames,int fps,bool loop){ if(frames<=0||fps<=0) return -1; int f=int((uint64_t(t)*fps)/1000); if(loop) return f%frames; return f>=frames?frames-1:f; }
std::vector<uint8_t> ghostlink_encode(uint8_t cmd,const std::string& text){ std::vector<uint8_t> o; o.push_back('G');o.push_back('L');o.push_back(cmd);o.push_back(uint8_t(text.size())); for(char c:text)o.push_back(uint8_t(c)); uint16_t crc=crc16_ccitt(o.data(),o.size()); o.push_back(uint8_t(crc&0xff)); o.push_back(uint8_t(crc>>8)); return o; }
bool ghostlink_decode(const uint8_t* d,std::size_t n,uint8_t& cmd,std::string& text){ if(n<6||d[0]!='G'||d[1]!='L') return false; uint16_t want=crc16_ccitt(d,n-2); uint16_t got=uint16_t(d[n-2])|(uint16_t(d[n-1])<<8); if(want!=got) return false; cmd=d[2]; uint8_t len=d[3]; if(4+len+2!=n) return false; text.assign(reinterpret_cast<const char*>(d+4),len); return true; }
bool esp_image_validate(const uint8_t* d,std::size_t n,std::string& why){ if(n<24){ why="image too small"; return false; } if(d[0]!=0xE9){ why="bad ESP image magic (not 0xE9)"; return false; } if(d[1]==0||d[1]>16){ why="segment count out of range"; return false; } if(n>3145728){ why="image exceeds the 3 MB app partition (board #1 huge_app)"; return false; } why="ok"; return true; }
std::vector<uint8_t> waterfall_row(const std::vector<float>& mags,int width){ std::vector<uint8_t> o; if(mags.empty()||width<=0) return o; for(int i=0;i<width;++i){ float v=mags[std::size_t((uint64_t(i)*mags.size())/uint64_t(width))]; double norm=(v+100.0)/70.0; if(norm<0)norm=0; if(norm>1)norm=1; o.push_back(uint8_t(norm*255)); } return o; }
} // namespace ctf
namespace ctf {
bool MassStorageMode::enter(){ if(exposed) return false; exposed=true; return true; }
bool MassStorageMode::exit(){ if(!exposed) return false; exposed=false; return true; }
bool hid_boot_report_decode(const uint8_t* d, std::size_t n, HidReport& out){ if(n<8) return false; out.mods=d[0]; out.keys.clear(); for(int i=2;i<8;++i) if(d[i]) out.keys.push_back(d[i]); return true; }
char hid_key_ascii(uint8_t code, bool shift){ if(code>=4&&code<=29){ char c=char('a'+(code-4)); return shift?char(c-'a'+'A'):c; } if(code>=30&&code<=38) return "123456789"[code-30]; if(code==39) return '0'; if(code==40) return '\n'; if(code==44) return ' '; return 0; }
std::string trackpad_gesture(int dx, int dy, bool two_finger){ if(two_finger) return dy<0?"scroll_up":(dy>0?"scroll_down":"two_finger_hold"); if(dx==0&&dy==0) return "tap"; return "move"; }
bool gsm800_log_parse(const std::string& line, int& rssi, std::string& state){ // shape: "GSM rssi=17 state=REG"
  auto p=line.find("rssi="); if(p==std::string::npos) return false; rssi=std::atoi(line.c_str()+p+5); auto q=line.find("state="); if(q==std::string::npos) return false; state=line.substr(q+6); return true; }
} // namespace ctf
