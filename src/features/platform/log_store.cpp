#include "features/platform/log_store.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "features/tools/ctf_crypto.h"
namespace ctf {
namespace {
std::string esc(const std::string &s){ std::string o; for(char c:s){ if(c=='\\')o+="\\\\"; else if(c=='\t')o+="\\t"; else if(c=='\n')o+="\\n"; else if(c=='\r')o+="\\r"; else o+=c; } return o; }
bool unesc(const std::string &s,std::string &o){ o.clear(); for(std::size_t i=0;i<s.size();++i){ if(s[i]=='\\'){ if(++i>=s.size())return false; if(s[i]=='t')o+='\t'; else if(s[i]=='n')o+='\n'; else if(s[i]=='r')o+='\r'; else if(s[i]=='\\')o+='\\'; else return false; } else o+=s[i]; } return true; }
std::string fmt(double v){ char b[32]; std::snprintf(b,sizeof(b),"%.6f",v); return b; }
std::string jesc(const std::string &s){ std::string o; for(unsigned char c:s){ if(c=='"')o+="\\\""; else if(c=='\\')o+="\\\\"; else if(c=='\n')o+="\\n"; else if(c=='\r')o+="\\r"; else if(c=='\t')o+="\\t"; else if(c<0x20){ char b[8]; std::snprintf(b,sizeof(b),"\\u%04x",c); o+=b; } else o+=(char)c; } return o; }
std::string csvq(const std::string &s){ if(s.find_first_of(",\"\n\r")==std::string::npos) return s; std::string o="\""; for(char c:s){ if(c=='"')o+="\"\""; else o+=c; } o+="\""; return o; }
std::string xesc(const std::string &s){ std::string o; for(char c:s){ if(c=='&')o+="&amp;"; else if(c=='<')o+="&lt;"; else if(c=='>')o+="&gt;"; else o+=c; } return o; }
void put_u32le(std::vector<uint8_t>&o,uint32_t v){ for(int i=0;i<4;i++)o.push_back(uint8_t(v>>(8*i))); }
void put_u16le(std::vector<uint8_t>&o,uint16_t v){ o.push_back(uint8_t(v)); o.push_back(uint8_t(v>>8)); }
bool read_text(Storage &st,const std::string &p,std::string &t){ std::vector<uint8_t> b; if(!st.read_file(p,b))return false; t.assign((const char*)b.data(),b.size()); return true; }
std::vector<std::string> lines_of(const std::string &t){ std::vector<std::string> v; std::size_t pos=0; while(pos<t.size()){ auto nl=t.find('\n',pos); std::string l=t.substr(pos,nl==std::string::npos?nl:nl-pos); if(!l.empty())v.push_back(l); if(nl==std::string::npos)break; pos=nl+1; } return v; }
} // anon
void log_stamp_position(LogRecord &r,const GpsFix &fix){ if(!fix.valid) return; if(!std::isfinite(fix.lat)||!std::isfinite(fix.lon))return; if(fix.lat<-90||fix.lat>90||fix.lon<-180||fix.lon>180)return; r.has_position=true; r.lat=fix.lat; r.lon=fix.lon; r.alt_m=fix.alt_m; }
void log_stamp_from_source(LogRecord &r,PositionSource *src){ if(!src)return; GpsFix f; if(src->current_fix(f)) log_stamp_position(r,f); }
std::string log_record_canonical(const LogRecord &r){
  std::string s=std::to_string(r.seq); s+='\t'; s+=std::to_string(r.ts); s+='\t'; s+=esc(r.source_feature); s+='\t'; s+=esc(r.detection_context); s+='\t'; s+=esc(r.detail); s+='\t'; s+=(r.tier==LogTier::kSentryAlwaysOn?"sentry":"detailed"); s+='\t';
  if(r.has_position){ s+=fmt(r.lat); s+=','; s+=fmt(r.lon); s+=','; s+=fmt(r.alt_m); } else s+="nopos"; return s; }
bool log_record_parse(const std::string &line,LogRecord &out){
  std::vector<std::string> f; std::string cur; for(std::size_t i=0;i<=line.size();++i){ if(i==line.size()||line[i]=='\t'){f.push_back(cur);cur.clear();} else cur+=line[i]; }
  if(f.size()!=7) return false;
  try{ out.seq=std::stoull(f[0]); out.ts=(uint32_t)std::stoul(f[1]); }catch(...){return false;}
  if(!unesc(f[2],out.source_feature)||!unesc(f[3],out.detection_context)||!unesc(f[4],out.detail))return false;
  if(f[5]=="sentry")out.tier=LogTier::kSentryAlwaysOn; else if(f[5]=="detailed")out.tier=LogTier::kDetailedSdGated; else return false;
  if(f[6]=="nopos"){out.has_position=false;} else { auto c1=f[6].find(','); auto c2=f[6].find(',',c1+1); if(c1==std::string::npos||c2==std::string::npos)return false; out.lat=std::strtod(f[6].substr(0,c1).c_str(),nullptr); out.lon=std::strtod(f[6].substr(c1+1,c2-c1-1).c_str(),nullptr); out.alt_m=std::strtod(f[6].substr(c2+1).c_str(),nullptr); out.has_position=true; } return true; }
std::string log_record_json(const LogRecord &r){
  std::string s="{\"seq\":"+std::to_string(r.seq)+",\"ts\":"+std::to_string(r.ts)+",\"source_feature\":\""+jesc(r.source_feature)+"\",\"detection_context\":\""+jesc(r.detection_context)+"\",\"detail\":\""+jesc(r.detail)+"\",\"tier\":\""+(r.tier==LogTier::kSentryAlwaysOn?"sentry":"detailed")+"\"";
  if(r.has_position) s+=",\"lat\":"+fmt(r.lat)+",\"lon\":"+fmt(r.lon)+",\"alt_m\":"+fmt(r.alt_m); else s+=",\"lat\":null,\"lon\":null,\"alt_m\":null";
  s+="}"; return s; }
// Ring
bool SentryRing::append(const LogRecord &r){ std::string line=log_record_canonical(r); std::size_t need=line.size()+1; if(need>cap_)return false; while(bytes_+need>cap_&&!items_.empty()){ bytes_-=log_record_canonical(items_.front()).size()+1; items_.erase(items_.begin()); overwritten_++; } items_.push_back(r); bytes_+=need; return true; }
std::vector<LogRecord> SentryRing::records() const { return items_; }
// Rotating file
RotatingFileLog::RotatingFileLog(Storage &st,std::string p,std::size_t cap):st_(st),path_(std::move(p)),cap_(cap){}
StorageProblem RotatingFileLog::append(const LogRecord &r){
  std::string line=log_record_canonical(r); if(line.size()+1>cap_)return StorageProblem::kEmptyWrite;
  std::string text; read_text(st_,path_,text); auto ls=lines_of(text);
  std::size_t total=line.size()+1; for(auto &l:ls)total+=l.size()+1;
  while(total>cap_&&!ls.empty()){ total-=ls.front().size()+1; ls.erase(ls.begin()); rotated_out_++; }
  std::string out; for(auto &l:ls){out+=l; out+='\n';} out+=line; out+='\n';
  return verified_write(st_,path_,out); }
bool RotatingFileLog::read_all(std::vector<LogRecord>&out){ out.clear(); std::string t; if(!read_text(st_,path_,t))return false; for(auto &l:lines_of(t)){ LogRecord r; if(log_record_parse(l,r))out.push_back(r);} return true; }
// LogStore
LogStore::LogStore(Storage &sd,Storage &internal,std::size_t cap):sd_(sd),internal_(internal,kSentryInternalPath,cap),ring_(cap){}
LogWriteResult LogStore::append(const LogRecord &in){
  LogWriteResult res; if(in.source_feature.empty()){ res.problem=StorageProblem::kIoError; res.honesty_note="not logging: record has no source feature (provenance required)"; return res; }
  LogRecord r=in; if(r.seq==0)r.seq=next_seq_; next_seq_=std::max<uint64_t>(next_seq_,r.seq+1);
  auto sdprobe=sd_.probe(); bool sdok=sdprobe.present&&sdprobe.writable;
  if(r.tier==LogTier::kSentryAlwaysOn){
    // Always-on: internal rotation first (can never fill device)
    ring_.append(r); auto p=internal_.append(r);
    if(p==StorageProblem::kNone){res.recorded=true;res.on_internal=true;}
    else {res.problem=p; res.honesty_note="sentry internal log failed: "+std::string(storage_problem_text(p));}
    if(sdok){ // also full store on SD when present
      std::string text; read_text(sd_,kPlatformLogPath,text); if(!text.empty()&&text.back()!='\n')text+='\n'; text+=log_record_canonical(r); text+='\n';
      auto vp=verified_write(sd_,kPlatformLogPath,text); if(vp==StorageProblem::kNone)res.on_sd=true; }
    else if(res.recorded){ res.honesty_note="sentry logging to internal rotation only; no SD card for full log store"; }
  } else {
    if(!sdok){ res.problem=sdprobe.problem==StorageProblem::kNone?StorageProblem::kAbsent:sdprobe.problem; res.honesty_note="not logging: detailed logs need an SD card and none is usable ("+std::string(storage_problem_text(res.problem))+")"; return res; }
    std::string text; read_text(sd_,kPlatformLogPath,text); if(!text.empty()&&text.back()!='\n')text+='\n'; text+=log_record_canonical(r); text+='\n';
    auto vp=verified_write(sd_,kPlatformLogPath,text); res.problem=vp; res.recorded=(vp==StorageProblem::kNone); res.on_sd=res.recorded; if(!res.recorded)res.honesty_note="not logging: SD write did not verify ("+std::string(storage_problem_text(vp))+")";
  } return res; }
LoggingState LogStore::state(){
  LoggingState s; auto p=sd_.probe(); s.sd_present=p.present; s.sd_writable=p.writable; s.sd_problem=p.problem; s.detailed_logging=p.present&&p.writable; s.sentry_logging=true; s.internal_rotating=true; s.internal_bytes=ring_.bytes_used(); s.internal_cap=ring_.cap_bytes(); s.internal_overwritten=ring_.overwritten();
  s.summary = s.detailed_logging ? "Logging: sentry (internal rotation + SD) and detailed logs to SD card" : "Logging: sentry to internal rotation only (capped, oldest overwritten); detailed logs NOT recording - no SD card"; return s; }
bool LogStore::read_sd_all(std::vector<LogRecord>&out){ out.clear(); std::string t; if(!read_text(sd_,kPlatformLogPath,t))return false; for(auto &l:lines_of(t)){LogRecord r; if(log_record_parse(l,r))out.push_back(r);} return true; }
bool LogStore::read_internal_all(std::vector<LogRecord>&out){ return internal_.read_all(out); }
bool LogStore::read_all_merged(std::vector<LogRecord>&out){ std::vector<LogRecord> a,b; read_internal_all(a); read_sd_all(b); out=a; for(auto &r:b){ bool dup=false; for(auto &x:a)if(x.seq==r.seq)dup=true; if(!dup)out.push_back(r);} std::sort(out.begin(),out.end(),[](const LogRecord&x,const LogRecord&y){return x.seq<y.seq;}); return true; }
// Export
std::string build_log_json(const std::vector<LogRecord>&recs){ std::string s="["; for(std::size_t i=0;i<recs.size();++i){ if(i)s+=","; s+=log_record_json(recs[i]); } s+="]"; return s; }
std::string build_log_jsonl(const std::vector<LogRecord>&recs){ std::string s; for(auto &r:recs){s+=log_record_json(r); s+='\n';} return s; }
std::string build_log_csv(const std::vector<LogRecord>&recs){ std::string s="seq,ts,source_feature,detection_context,detail,tier,lat,lon,alt_m\n"; for(auto &r:recs){ s+=std::to_string(r.seq); s+=","+std::to_string(r.ts); s+=","+csvq(r.source_feature); s+=","+csvq(r.detection_context); s+=","+csvq(r.detail); s+=","; s+=(r.tier==LogTier::kSentryAlwaysOn?"sentry":"detailed"); if(r.has_position){ s+=","+fmt(r.lat); s+=","+fmt(r.lon); s+=","+fmt(r.alt_m); } else { s+=",,,"; } s+="\n"; } return s; }
std::string build_log_kml(const std::vector<LogRecord>&recs){ std::size_t un=0; for(auto &r:recs)if(!r.has_position)un++; std::string s="<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<kml xmlns=\"http://www.opengis.net/kml/2.2\"><Document>\n<!-- unlocated records omitted: "+std::to_string(un)+" -->\n"; for(auto &r:recs){ if(!r.has_position)continue; s+="<Placemark><name>"+xesc(r.source_feature)+"</name><description>"+xesc(r.detection_context+" "+r.detail)+"</description><Point><coordinates>"+fmt(r.lon)+","+fmt(r.lat)+","+fmt(r.alt_m)+"</coordinates></Point></Placemark>\n"; } s+="</Document></kml>\n"; return s; }
std::vector<uint8_t> build_pcap(const std::vector<CapturedFrame>&frames){ std::vector<uint8_t> o; put_u32le(o,0xa1b2c3d4); put_u16le(o,2); put_u16le(o,4); put_u32le(o,0); put_u32le(o,0); put_u32le(o,262144); put_u32le(o,frames.empty()?127:frames[0].linktype); for(auto &f:frames){ put_u32le(o,f.ts_sec); put_u32le(o,f.ts_usec); put_u32le(o,(uint32_t)f.data.size()); put_u32le(o,(uint32_t)f.data.size()); o.insert(o.end(),f.data.begin(),f.data.end()); } return o; }
std::vector<uint8_t> build_pcapng(const std::vector<CapturedFrame>&frames){
  std::vector<uint8_t> o; auto block=[&](uint32_t type,const std::vector<uint8_t>&body){ uint32_t total=12+(uint32_t)body.size(); while(((total)%4)!=0){total++;} // pad body separately below not needed if body padded
    put_u32le(o,type); put_u32le(o,total); o.insert(o.end(),body.begin(),body.end()); // caller ensures padded body
    put_u32le(o,total); };
  // SHB body: byte-order magic, version 1.0, section length -1 (28 bytes total block)
  { std::vector<uint8_t> b; put_u32le(b,0x1A2B3C4D); put_u16le(b,1); put_u16le(b,0); put_u32le(b,0xFFFFFFFF); put_u32le(b,0xFFFFFFFF); block(0x0A0D0D0A,b); }
  { std::vector<uint8_t> b; put_u16le(b,frames.empty()?(uint16_t)127:(uint16_t)frames[0].linktype); put_u16le(b,0); put_u32le(b,262144); block(0x00000001,b); }
  for(auto &f:frames){ std::vector<uint8_t> b; put_u32le(b,0); put_u32le(b,0); put_u32le(b,f.ts_sec); put_u32le(b,f.ts_usec); put_u32le(b,(uint32_t)f.data.size()); put_u32le(b,(uint32_t)f.data.size()); b.insert(b.end(),f.data.begin(),f.data.end()); while(b.size()%4)b.push_back(0); block(0x00000006,b); } return o; }
bool pcap_validate(const uint8_t *d,std::size_t n){ return n>=24 && d[0]==0xd4 && d[1]==0xc3 && d[2]==0xb2 && d[3]==0xa1; } // little-endian magic on wire
bool pcapng_validate(const uint8_t *d,std::size_t n){ return n>=28 && d[0]==0x0A && d[1]==0x0D && d[2]==0x0D && d[3]==0x0A; }
std::vector<LogRecord> log_redact_copy(const std::vector<LogRecord>&recs,const RedactOptions&opt){ auto out=recs; for(auto &r:out){ if(opt.strip_location){r.has_position=false;r.lat=r.lon=r.alt_m=0;} for(auto &id:opt.own_ids){ auto rep=[&](std::string &s){ std::size_t p=0; while((p=s.find(id,p))!=std::string::npos){ s.replace(p,id.size(),"[redacted]"); p+=10; } }; rep(r.detection_context); rep(r.detail); } } return out; }
ExportFileResult2 export_write(Storage &st,const std::string &path,const std::string &text){ ExportFileResult2 r; r.name=path; r.problem=verified_write(st,path,text); r.bytes=text.size(); if(text.empty())r.problem=StorageProblem::kEmptyWrite; return r; }
ExportFileResult2 export_write(Storage &st,const std::string &path,const std::vector<uint8_t>&bytes){ ExportFileResult2 r; r.name=path; r.problem=bytes.empty()?StorageProblem::kEmptyWrite:verified_write(st,path,bytes.data(),bytes.size()); r.bytes=bytes.size(); return r; }
std::string build_export_manifest(const std::vector<std::pair<std::string,std::string>>&files){ std::string s; for(auto &kv:files){ uint8_t h[32]; sha256((const uint8_t*)kv.second.data(),kv.second.size(),h); char hex[65]; for(int i=0;i<32;i++)std::snprintf(hex+i*2,3,"%02x",h[i]); s+=hex; s+="  "; s+=kv.first; s+="\n"; } return s; }
} // namespace ctf
