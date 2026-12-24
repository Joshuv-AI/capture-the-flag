#include "pos_census.h"
#include <cctype>
#include <cstdio>
#include <cstring>
// NOTE: no socket / connect / print / probe includes exist in this
// file by design -- the no-active-probe host test greps for them.
namespace {
std::string upper(std::string s){for(char&c:s)c=std::toupper((unsigned char)c);return s;}
bool parse_mac(const std::string&s,uint8_t m[6]){
  std::string u=upper(s); unsigned v[6]; char tail;
  if(std::sscanf(u.c_str(),"%02x:%02x:%02x:%02x:%02x:%02x%c",&v[0],&v[1],&v[2],&v[3],&v[4],&v[5],&tail)!=6)return false;
  for(int i=0;i<6;i++)m[i]=(uint8_t)v[i];
  return true;
}
uint32_t oui24(const uint8_t m[6]){return (uint32_t(m[0])<<16)|(m[1]<<8)|m[2];}
uint32_t prefix28(const uint8_t m[6]){return (oui24(m)<<4)|(m[3]>>4);}
PosClass class_from(const std::string&s){
  if(s=="register")return POS_REGISTER;
  if(s=="payment_terminal")return POS_PAYMENT_TERMINAL;
  if(s=="receipt_printer")return POS_RECEIPT_PRINTER;
  if(s=="peripheral")return POS_PERIPHERAL;
  return POS_DEVICE_UNKNOWN;
}
}  // namespace
std::vector<PosPackEntry> pos_pack_default(){
  auto L=[](uint32_t p,const char*v,PosClass c,bool sq=false){PosPackEntry e;e.prefix=p;e.vendor=v;e.cls=c;e.square_dedicated=sq;return e;};
  auto M=[](uint32_t p,const char*v,PosClass c,bool sq=false){PosPackEntry e;e.is_28bit=true;e.prefix=p;e.vendor=v;e.cls=c;e.shared_allocation=true;e.square_dedicated=sq;return e;};
  return {
    // Verifone MA-L (docs/POS-CENSUS.md Signal 1)
    L(0x000B4F,"Verifone",POS_PAYMENT_TERMINAL),L(0x60C798,"Verifone",POS_PAYMENT_TERMINAL),
    L(0x88BF35,"Verifone",POS_PAYMENT_TERMINAL),L(0xA46011,"Verifone",POS_PAYMENT_TERMINAL),
    L(0xE805DC,"Verifone",POS_PAYMENT_TERMINAL),
    // Verifone MA-M 28-bit, VeriFone Systems (China) -- shared allocation caveat
    M(0x50FACB8,"Verifone",POS_PAYMENT_TERMINAL),M(0x18C3F46,"Verifone",POS_PAYMENT_TERMINAL),
    M(0xC82C2B8,"Verifone",POS_PAYMENT_TERMINAL),
    // Ingenico MA-L x7
    L(0x547F54,"Ingenico",POS_PAYMENT_TERMINAL),L(0x54E140,"Ingenico",POS_PAYMENT_TERMINAL),
    L(0x38EFE3,"Ingenico",POS_PAYMENT_TERMINAL),L(0xB40016,"Ingenico",POS_PAYMENT_TERMINAL),
    L(0x101EDA,"Ingenico",POS_PAYMENT_TERMINAL),L(0x44D47F,"Ingenico",POS_PAYMENT_TERMINAL),
    L(0x000381,"Ingenico",POS_PAYMENT_TERMINAL),
    // Epson receipt printers: ONLY 00:00:48 asserted (further blocks ungrounded here)
    L(0x000048,"Epson",POS_RECEIPT_PRINTER),
    // Toshiba TEC only. Plain-Toshiba OUIs are deliberately ABSENT:
    // they are laptop/NIC evidence, never POS evidence.
    L(0xC83A1B,"Toshiba TEC",POS_DEVICE_UNKNOWN),
    // Square dedicated hardware (Signal 7)
    L(0x445925,"Square",POS_REGISTER,true),
    // Square older 28-bit partials -- shared-allocation caveat applies
    M(0x2CD141D,"Square",POS_REGISTER,true),M(0x8C476E5,"Square",POS_REGISTER,true),
    M(0x1C59746,"Square",POS_REGISTER,true),
  };
}
std::size_t pos_pack_parse(const std::string&text,std::vector<PosPackEntry>&out){
  std::size_t accepted=0; std::size_t pos=0;
  while(pos<=text.size()){
    std::size_t nl=text.find('\n',pos); std::string line=text.substr(pos,nl==std::string::npos?std::string::npos:nl-pos);
    pos=(nl==std::string::npos)?text.size()+1:nl+1;
    if(line.empty()||line[0]=='#')continue;
    // split by '|'
    std::vector<std::string> f; std::size_t p=0;
    while(true){std::size_t b=line.find('|',p);f.push_back(line.substr(p,b==std::string::npos?std::string::npos:b-p));if(b==std::string::npos)break;p=b+1;}
    if(f.size()!=4)continue;
    bool is28=f[0]=="oui28"; if(f[0]!="oui24"&&!is28)continue;
    std::string hex=upper(f[1]); if(hex.size()!=(is28?7u:6u))continue;
    uint32_t v=0; bool ok=true; for(char c:hex){v<<=4; if(c>='0'&&c<='9')v|=c-'0'; else if(c>='A'&&c<='F')v|=c-'A'+10; else ok=false;}
    if(!ok||f[2].empty())continue;
    PosPackEntry e; e.is_28bit=is28; e.prefix=v; e.vendor=f[2]; e.cls=class_from(f[3]);
    e.shared_allocation=is28; e.square_dedicated=(f[2]=="Square");
    out.push_back(e); ++accepted;
  }
  return accepted;
}
bool pos_is_square_reader_name(const std::string&n){
  const std::string pre="Square Reader ";
  if(n.rfind(pre,0)!=0||n.size()!=pre.size()+4)return false;
  for(std::size_t i=pre.size();i<n.size();i++)if(!std::isdigit((unsigned char)n[i]))return false;
  return true;
}
bool pos_is_square_domain(const std::string&name){
  static const char* kDomains[]={"squareup.com","issquareup.com","squareup1.com","squareup2.com",
    "squarecdn.com","cash.me","cash.app","sqaddons.com","health.afterpay.com"};
  std::string n=name; for(char&c:n)c=std::tolower((unsigned char)c);
  while(!n.empty()&&n.back()=='.')n.pop_back();
  for(const char*d:kDomains){std::string dom=d; if(n==dom)return true;
    if(n.size()>dom.size()&&n.compare(n.size()-dom.size(),dom.size(),dom)==0&&n[n.size()-dom.size()-1]=='.')return true;}
  return false;
}
bool pos_ip_in_square_ranges(const std::string&ip){
  unsigned a,b,c,d; char t; if(std::sscanf(ip.c_str(),"%u.%u.%u.%u%c",&a,&b,&c,&d,&t)!=4)return false;
  if(a>255||b>255||c>255||d>255)return false;
  uint32_t v=(a<<24)|(b<<16)|(c<<8)|d;
  auto in=[&](uint32_t base,int bits){uint32_t mask=bits?~0u<<(32-bits):0;return (v&mask)==(base&mask);};
  return in((74u<<24)|(122u<<16)|(184u<<8),21)||in((103u<<24)|(31u<<16)|(216u<<8),22)||in((185u<<24)|(57u<<16)|(56u<<8),22);
}
const char* pos_class_name(PosClass c){
  switch(c){case POS_REGISTER:return "register";case POS_PAYMENT_TERMINAL:return "payment_terminal";
    case POS_RECEIPT_PRINTER:return "receipt_printer";case POS_PERIPHERAL:return "pos_peripheral";
    case POS_DEVICE_UNKNOWN:return "pos_device_unknown";default:return "unknown";}
}
std::string pos_signals_name(uint32_t s){
  std::string o; auto add=[&](uint32_t b,const char*n){if(s&b){if(!o.empty())o+=",";o+=n;}};
  add(POS_SIG_OUI24,"oui24");add(POS_SIG_OUI28,"oui28");add(POS_SIG_PORT9100,"port9100_corroboration");
  add(POS_SIG_EPOS,"epos_corroboration");add(POS_SIG_SQUARE_BLE_NAME,"square_ble_name");
  add(POS_SIG_SQUARE_SERVER,"square_server");add(POS_SIG_SQUARE_OUI,"square_oui");
  return o.empty()?"none":o;
}
PosClassification pos_classify_host(const PosLanHost&h){return pos_classify_host(h,pos_pack_default());}
PosClassification pos_classify_host(const PosLanHost&h,const std::vector<PosPackEntry>&pack){
  PosClassification r; uint8_t m[6];
  if(parse_mac(h.mac,m)){
    for(const auto&e:pack){ if(e.is_28bit)continue;
      if(oui24(m)==e.prefix){ r.vendor=e.vendor;r.cls=e.cls;r.signals|=POS_SIG_OUI24;r.pos_verdict=true;
        if(e.square_dedicated){r.signals|=POS_SIG_SQUARE_OUI;r.square_indicated=true;r.square_signal="square_oui";} break; } }
    if(!r.pos_verdict) for(const auto&e:pack){ if(!e.is_28bit)continue;
      if(prefix28(m)==e.prefix){ r.vendor=e.vendor;r.cls=e.cls;r.signals|=POS_SIG_OUI28;r.pos_verdict=true;
        r.caveat="28-bit shared allocation: attribution at the full 28-bit boundary only";
        if(e.square_dedicated){r.signals|=POS_SIG_SQUARE_OUI;r.square_indicated=true;r.square_signal="square_oui";} break; } }
  }
  bool corr=false;
  for(uint16_t p:h.open_ports)if(p==9100){r.signals|=POS_SIG_PORT9100;corr=true;}
  for(const auto&s:h.services)if(s=="epos"||s=="ePOS"){r.signals|=POS_SIG_EPOS;corr=true;}
  // Square-server inference (Signal 6): DNS / SNI / published-range dest IP.
  bool sq=false; for(const auto&n:h.dns_names)if(pos_is_square_domain(n))sq=true;
  for(const auto&n:h.sni_names)if(pos_is_square_domain(n))sq=true;
  for(const auto&ip:h.dest_ips)if(pos_ip_in_square_ranges(ip))sq=true;
  if(sq){ r.signals|=POS_SIG_SQUARE_SERVER; r.square_indicated=true;
    if(r.square_signal.empty())r.square_signal="square_server"; }
  r.corroboration_only=corr&&!r.pos_verdict&&!r.square_indicated;
  return r;
}
std::string PosRecord::summary() const {
  if(square_indicated) return "Square indicated ("+square_signal+")";
  if(pos_verdict) return std::string(pos_class_name(cls))+" "+vendor;
  return type;
}
PosRecord* PosCensusCollector::find(const std::string&mac){
  std::string u=upper(mac); for(auto&r:records_)if(upper(r.mac)==u)return &r; return nullptr;
}
std::size_t PosCensusCollector::consume(const PosSnapshot&snap){
  std::size_t created=0;
  for(const auto&h:snap.hosts){
    PosClassification c=pos_classify_host(h,pack_);
    // Corroboration alone and no-signal hosts are NOT census records:
    // they stay unknown LAN hosts in the regular census.
    if(!c.pos_verdict&&!c.square_indicated)continue;
    PosRecord* r=find(h.mac);
    if(!r){ PosRecord nr; nr.mac=upper(h.mac); nr.first_seen_s=snap.now_s; records_.push_back(nr); r=&records_.back(); ++created; }
    r->last_seen_s=snap.now_s; ++r->sightings;
    for(const auto&ip:h.ips){bool dup=false;for(auto&x:r->ips)if(x==ip)dup=true;if(!dup)r->ips.push_back(ip);}
    r->signals|=c.signals; if(c.pos_verdict){r->pos_verdict=true;r->vendor=c.vendor;r->cls=c.cls;}
    if(c.square_indicated){r->square_indicated=true;if(!c.square_signal.empty())r->square_signal=c.square_signal;}
    if(!c.caveat.empty())r->caveat=c.caveat;
    r->type=r->square_indicated&&!r->pos_verdict?"square_indicated":pos_class_name(r->cls);
  }
  for(const auto&b:snap.ble){
    if(!pos_is_square_reader_name(b.name))continue;
    PosRecord* r=find(b.mac);
    if(!r){ PosRecord nr; nr.mac=upper(b.mac); nr.first_seen_s=snap.now_s; records_.push_back(nr); r=&records_.back(); ++created; }
    r->last_seen_s=snap.now_s; ++r->sightings; r->signals|=POS_SIG_SQUARE_BLE_NAME;
    r->square_indicated=true; r->square_signal="square_ble_name"; r->vendor="Square"; r->cls=POS_PERIPHERAL;
    r->type="square_reader";
  }
  return created;
}
PosDiff pos_census_diff(const std::vector<PosRecord>&prev,const std::vector<PosRecord>&curr){
  PosDiff d; auto has=[&](const std::vector<PosRecord>&v,const std::string&mac){for(auto&r:v)if(upper(r.mac)==upper(mac))return true;return false;};
  for(auto&r:curr)if(!has(prev,r.mac))d.appeared.push_back(r.mac);
  for(auto&r:prev)if(!has(curr,r.mac))d.disappeared.push_back(r.mac);
  return d;
}
void pos_summary(char*buf,std::size_t n,const std::vector<PosRecord>&recs){
  unsigned verdicts=0,square=0; for(auto&r:recs){if(r.pos_verdict)++verdicts;if(r.square_indicated)++square;}
  std::snprintf(buf,n,"Register / POS Census\nRecords: %zu\nPOS verdicts (OUI): %u\nSquare indicated: %u\nDetection only - no interaction.",
                recs.size(),verdicts,square);
}
