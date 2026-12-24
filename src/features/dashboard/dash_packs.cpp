#include "features/dashboard/dash_packs.h"
#include <cstring>
#include "features/tools/ctf_crypto.h"
#include "features/tools/tools_files.h"
namespace ctf { namespace dash {
namespace {
PackVerifyFn g_verify=nullptr; uint8_t g_pub[32]; bool g_bound=false;
// --- tiny JSON helpers (no external lib in tree): string-field + raw object extraction ---
std::size_t find_key(const std::string&s,const std::string&key,std::size_t from=0){
  std::string pat="\""+key+"\""; std::size_t p=s.find(pat,from); if(p==std::string::npos) return p;
  std::size_t c=s.find(':',p+pat.size()); return c==std::string::npos?std::string::npos:c+1; }
bool json_string_at(const std::string&s,std::size_t pos,std::string&out,std::size_t&end){
  while(pos<s.size()&&(s[pos]==' '||s[pos]=='\n'||s[pos]=='\r'||s[pos]=='\t')) pos++;
  if(pos>=s.size()||s[pos]!='"') return false; out.clear(); pos++;
  for(;pos<s.size();pos++){ char c=s[pos]; if(c=='"'){end=pos+1;return true;}
    if(c=='\\'&&pos+1<s.size()){pos++; char e=s[pos]; out+=(e=='n'?'\n':e=='t'?'\t':e=='r'?'\r':e);} else out+=c; } return false; }
bool field_string(const std::string&s,const std::string&key,std::string&out){
  std::size_t p=find_key(s,key); if(p==std::string::npos) return false; std::size_t e; return json_string_at(s,p,out,e); }
bool field_raw_object(const std::string&s,const std::string&key,std::string&out){
  std::size_t p=find_key(s,key); if(p==std::string::npos) return false;
  while(p<s.size()&&s[p]!='{') { if(s[p]==','||s[p]=='}') return false; p++; }
  if(p>=s.size()) return false; int depth=0; bool in=false,esc=false;
  for(std::size_t i=p;i<s.size();i++){ char c=s[i];
    if(in){ if(esc)esc=false; else if(c=='\\')esc=true; else if(c=='"')in=false; continue; }
    if(c=='"')in=true; else if(c=='{')depth++; else if(c=='}'){depth--; if(depth==0){out=s.substr(p,i-p+1);return true;}} } return false; }
bool field_number(const std::string&s,const std::string&key,double&out){
  std::size_t p=find_key(s,key); if(p==std::string::npos) return false;
  while(p<s.size()&&(s[p]==' '||s[p]=='\t'))p++; if(p>=s.size()||s.compare(p,4,"null")==0) return false;
  try{out=std::stod(s.substr(p));}catch(...){return false;} return true; }
void field_string_array(const std::string&obj,const std::string&key,std::vector<std::string>&out){
  std::size_t p=find_key(obj,key); if(p==std::string::npos) return;
  std::size_t b=obj.find('[',p); if(b==std::string::npos) return; std::size_t i=b+1;
  while(i<obj.size()&&obj[i]!=']'){ std::string v; std::size_t e; if(json_string_at(obj,i,v,e)){out.push_back(v); i=e;} else i++; } }
// Extract top-level objects of the "records" array by brace balancing.
bool records_array_objects(const std::string&s,std::vector<std::string>&objs){
  std::size_t p=find_key(s,"records"); if(p==std::string::npos) return false;
  std::size_t b=s.find('[',p); if(b==std::string::npos) return false;
  int depth=0; bool in=false,esc=false; std::size_t start=std::string::npos;
  for(std::size_t i=b;i<s.size();i++){ char c=s[i];
    if(in){ if(esc)esc=false; else if(c=='\\')esc=true; else if(c=='"')in=false; continue; }
    if(c=='"'){in=true;continue;} if(c=='{'){ if(depth==0)start=i; depth++; }
    else if(c=='}'){ depth--; if(depth==0&&start!=std::string::npos){objs.push_back(s.substr(start,i-start+1)); start=std::string::npos;} }
    else if(c==']'&&depth==0){ return true; } } return false; }
} // namespace
bool verdict_pack_verify_adapter(const uint8_t *pack, std::size_t len, const uint8_t signer_pub[32]){
  if(!pack) return false; std::vector<uint8_t> v(pack,pack+len); return pack_verify(v,signer_pub); }
void verdict_packs_bind_verifier(PackVerifyFn fn,const uint8_t pub[32]){
  g_verify=fn; if(pub){std::memcpy(g_pub,pub,32); g_bound=true;} else g_bound=false; }
const KarrVerdictRecord* KarrVerdictDb::find(const std::string&id) const {
  for(auto&r:records) if(r.fingerprint_id==id) return &r; return nullptr; }
bool karr_verdicts_parse(const std::string&payload,std::vector<KarrVerdictRecord>&out,std::string&why){
  out.clear(); if(payload.empty()||payload.find('{')==std::string::npos){why="payload is not a JSON object";return false;}
  std::vector<std::string> objs; if(!records_array_objects(payload,objs)||objs.empty()){why="payload has no records array / no records";return false;}
  for(auto&obj:objs){ KarrVerdictRecord r; r.raw_json=obj;
    if(!field_string(obj,"fingerprint_id",r.fingerprint_id)) field_string(obj,"id",r.fingerprint_id);
    if(r.fingerprint_id.empty()){why="record without fingerprint_id/id";out.clear();return false;}
    if(!field_string(obj,"channel",r.channel)) field_string(obj,"detection_channel",r.channel);
    if(r.channel=="ble"||r.channel.rfind("subghz",0)==0) { if(r.channel!="ble") r.channel="subghz"; }
    std::string fp; if(field_raw_object(obj,"fingerprint",fp)){ r.fingerprint_json=fp; field_string(fp,"confidence",r.confidence); field_string_array(fp,"sources",r.source_refs); }
    if(!field_string(obj,"verdict",r.verdict)){ std::string vobj; if(field_raw_object(obj,"verdict",vobj)) field_string(vobj,"category",r.verdict), field_string_array(vobj,"sources",r.source_refs); }
    if(r.verdict.empty()){why="record "+r.fingerprint_id+" without verdict";out.clear();return false;}
    if(r.confidence.empty()) field_string(obj,"confidence",r.confidence);
    double pv=0; if(field_number(obj,"prevalence_weight",pv)||field_number(obj,"prevalence_rank",pv)){r.has_prevalence=true;r.prevalence_weight=pv;}
    out.push_back(r); }
  return true; }
bool verdict_pack_build(const std::string&payload,uint32_t version,const uint8_t seed[32],std::vector<uint8_t>&out){
  out.clear(); const char* magic="CTFPACK1"; out.insert(out.end(),magic,magic+8);
  out.insert(out.end(),kVerdictPackId,kVerdictPackId+std::strlen(kVerdictPackId)); out.push_back(0);
  auto put32=[&](uint32_t v){for(int i=0;i<4;i++)out.push_back((uint8_t)(v>>(8*i)));};
  put32(version); put32((uint32_t)payload.size()); out.insert(out.end(),payload.begin(),payload.end());
  uint8_t sig[64]; ed25519_sign(seed,out.data(),out.size(),sig); out.insert(out.end(),sig,sig+64); return true; }
const char* verdict_apply_result_name(VerdictApplyResult r){ switch(r){
  case VerdictApplyResult::kApplied:return "applied"; case VerdictApplyResult::kRejectMalformed:return "reject_malformed";
  case VerdictApplyResult::kRejectUnverified:return "reject_unverified"; case VerdictApplyResult::kRejectWrongPack:return "reject_wrong_pack";
  default:return "reject_bad_payload"; } }
VerdictApplyResult VerdictPackStore::apply(const uint8_t*pack,std::size_t len,std::string&why){
  why.clear(); if(!pack||len==0){why="no pack bytes";return VerdictApplyResult::kRejectMalformed;}
  std::vector<uint8_t> bytes(pack,pack+len); PackInfo info; std::size_t body_off=0;
  if(!pack_inspect(bytes,info,body_off)){why="pack container malformed (CTFPACK1 inspect failed)";return VerdictApplyResult::kRejectMalformed;}
  if(info.name!=kVerdictPackId){why="not a karr-verdicts pack (name="+info.name+")";return VerdictApplyResult::kRejectWrongPack;}
  // Unbound-verifier rule, verbatim: no bound verifier -> loads nothing.
  if(!g_verify||!g_bound){why="verdict pack NOT loaded: no pack verifier is bound (unbound verifier loads nothing); KARR keeps the last verified pack";return VerdictApplyResult::kRejectUnverified;}
  if(!g_verify(pack,len,g_pub)){why="verdict pack NOT loaded: signature does not verify; KARR keeps the last verified pack";return VerdictApplyResult::kRejectUnverified;}
  std::string payload((const char*)bytes.data()+body_off,info.body_size);
  KarrVerdictDb staged; staged.version=info.version; std::string pwhy;
  if(!karr_verdicts_parse(payload,staged.records,pwhy)){why="verdict payload rejected, current DB unchanged: "+pwhy;return VerdictApplyResult::kRejectBadPayload;}
  staged.loaded=true; prev_=cur_; cur_=staged; // atomic swap only after full verify+parse
  return VerdictApplyResult::kApplied; }
bool VerdictPackStore::rollback(std::string&why){
  if(!prev_.loaded){why="no retained previous verdict pack to roll back to";return false;}
  cur_=prev_; prev_=KarrVerdictDb{}; return true; }
VerdictPackStore& verdict_pack_store(){ static VerdictPackStore s; return s; }
}} // namespace ctf::dash
