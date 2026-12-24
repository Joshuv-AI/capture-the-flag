#pragma once
#include "fridge_common.h"
#include <cstddef>
#include <cstdint>
#include <vector>
// M678 Commercial Refrigeration Control - Modbus RTU over RS-485,
// ADAPTER-GATED. Register maps are DATA TABLES transcribed from the pooled
// wb-mqtt-serial templates (MIT, bfb6f95), cited per family in .cpp.
// Danfoss: address = PNU-1, FC03 read / FC06 write. Eliwell: FC03 / FC16.
// Carel: Modbus side ONLY (analogue reg = Carel index, integer = index+100,
//   coils at same number, per Carel's published table in the template).
// AK-PC: NO table (docs-flagged, no template verified) - lookup returns none.
// Docs-only, NOT in any table: Dixell XR, Heatcraft intelliGen, KE2 Therm.
namespace fridge {
uint16_t modbus_crc16(const uint8_t* d, size_t n);
std::vector<uint8_t> mb_read(uint8_t addr, uint16_t reg, uint16_t count);            // FC03
std::vector<uint8_t> mb_write_single(uint8_t addr, uint16_t reg, uint16_t val);      // FC06
std::vector<uint8_t> mb_write_multi(uint8_t addr, uint16_t reg, const std::vector<uint16_t>& vals); // FC16
bool mb_parse_read(const std::vector<uint8_t>& f, uint8_t addr, std::vector<uint16_t>& out); // CRC + addr checked
struct RegDef { const char* name; uint16_t reg; double scale; double lo, hi; bool writable; const char* source; };
struct Family { const char* id; const RegDef* regs; size_t count; uint8_t write_fc; }; // 6 or 16
const Family* family_find(const char* id); // danfoss-ekc, eliwell-idnext, carel-ir33; nullptr for ak-pc / dixell-xr / heatcraft / ke2
const RegDef* reg_find(const Family& f, const char* name);
WStatus mb_write_verified(const Rs485Gate& g, const Family& f, const char* name, double value,
                          const std::function<bool(const std::vector<uint8_t>&)>& send,
                          const std::function<bool(uint16_t, uint16_t&)>& read_reg);
const char* const kDocsOnlyCommercial[] = {"Dixell XR (docs-only, not built)", "Heatcraft intelliGen (docs-only, not built)", "KE2 Therm (docs-only, not built)", "Danfoss AK-PC (docs-flagged, no map)", "Carel proprietary CAREL/pCO (not built, not claimed)"};
} // namespace fridge
