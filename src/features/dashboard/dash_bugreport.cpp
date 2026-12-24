#include "features/dashboard/dash_bugreport.h"
#include <cstdio>
namespace ctf { namespace dash {
namespace { ScreenshotSource *g_shot=nullptr;
std::string jesc2(const std::string&in){std::string o;for(char c:in){switch(c){case '"':o+="\\\"";break;case '\\':o+="\\\\";break;case '\n':o+="\\n";break;case '\r':o+="\\r";break;case '\t':o+="\\t";break;default:o+=c;}}return o;}
std::string js(const std::string&v){return "\""+jesc2(v)+"\"";} }
void bugreport_set_screenshot_source(ScreenshotSource*s){g_shot=s;}
std::string bugreport_state_json(const BugReportState&st){
  std::string o="{\"firmware_version\":"+js(st.firmware_version)+",\"board\":"+js(st.board);
  o+=",\"storage\":{\"sd_present\":"; o+=st.sd_present?"true":"false"; o+=",\"sd_logging\":"; o+=st.sd_logging?"true":"false";
  o+=",\"internal_rotating\":"; o+=st.internal_rotating?"true":"false"; o+="}";
  o+=",\"active_tuning_profile\":"+js(st.active_tuning_profile);
  o+=",\"last_reset_reason\":"+(st.last_reset_reason.empty()?std::string("\"none recorded\""):js(st.last_reset_reason));
  o+="}"; return o; }
std::string bugreport_versions_text(const BugReportState&st){
  std::string o="firmware: "+st.firmware_version+"\nboard: "+st.board+"\n";
  for(auto&p:st.pack_versions) o+="pack "+p.first+": "+p.second+"\n"; return o; }
BugReportResult build_bug_report(const std::vector<LogRecord>&records,const OwnSet&own,const BugReportState&state){
  BugReportResult res;
  // Redaction inherited WHOLE: the exact Safe Export pipeline + OwnSet.
  RedactResult rr = redact_records(records, own);
  std::string logs_json = records_to_json(rr.records);
  std::string state_json = bugreport_state_json(state);
  std::string versions = bugreport_versions_text(state);
  std::vector<uint8_t> shot; std::string shot_why; bool have_shot=false;
  if(g_shot) have_shot = g_shot->capture_png(shot,shot_why);
  if(!g_shot) shot_why="no screenshot source bound (framebuffer path unavailable)";
  if(have_shot&&shot.empty()){have_shot=false; shot_why="screenshot source returned an empty frame";}
  res.screenshot_included=have_shot;
  // Manifest entries (name,data) — screenshot listed either way.
  struct E{std::string name; std::string data; bool present; std::string missing_note;};
  std::vector<E> es;
  es.push_back({"logs/logs.json",logs_json,true,""});
  es.push_back({"state.json",state_json,true,""});
  es.push_back({"versions.txt",versions,true,""});
  if(have_shot) es.push_back({"screenshot.png",std::string((const char*)shot.data(),shot.size()),true,""});
  else es.push_back({"screenshot.png","",false,shot_why});
  // manifest.json: Safe Export manifest machinery (hash_manifest lines)
  // plus a JSON index naming every member and the missing screenshot.
  std::vector<ManifestEntry> ment; for(auto&e:es) if(e.present) ment.push_back({e.name,(const uint8_t*)e.data.data(),e.data.size()});
  std::string hashes = hash_manifest(ment);
  std::string man="{\"action\":"+js(kBugReportActionName)+",\"format\":\"safe-export-archive+hash-manifest\",\"redaction\":\"safe-export (inherited whole)\"";
  man+=",\"dropped_own_records\":"+std::to_string(rr.dropped)+",\"coords_stripped\":"+std::to_string(rr.coords_stripped);
  man+=",\"files\":[";
  bool first=true; for(auto&e:es){ if(!first)man+=","; first=false; man+="{\"name\":"+js(e.name)+",\"present\":"; man+=e.present?"true":"false";
    if(!e.present) man+=",\"missing\":"+js(e.missing_note); man+="}"; }
  man+="],\"sha256\":{";
  // embed per-file hashes from hash_manifest output lines
  first=true; std::size_t pos=0; for(auto&e:es){ if(!e.present) continue; std::size_t nl=hashes.find('\n',pos); std::string line=hashes.substr(pos,nl==std::string::npos?nl:nl-pos); pos=nl==std::string::npos?hashes.size():nl+1;
    if(!first)man+=","; first=false; man+=js(e.name)+":"+js(line.substr(0,64)); }
  man+="}}";
  std::vector<ZipEntry> ze; ze.push_back({"manifest.json",man});
  for(auto&e:es) if(e.present) ze.push_back({e.name,e.data});
  // MANIFEST.sha256 as in Safe Export archives (over members incl. manifest.json)
  std::vector<ManifestEntry> all; for(auto&z:ze) all.push_back({z.name,(const uint8_t*)z.data.data(),z.data.size()});
  ze.push_back({"MANIFEST.sha256",hash_manifest(all)});
  res.zip=build_zip(ze); res.manifest_json=man; res.ok=!res.zip.empty();
  res.note=have_shot?"bundle complete":"bundle complete; screenshot missing (named in manifest): "+shot_why;
  return res; }
}} // namespace ctf::dash
