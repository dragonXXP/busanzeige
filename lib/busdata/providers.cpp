#include "providers.h"
#include <cstring>

// New providers with a known protocol: add a row here and ship an update. First row is the default.
static const char* NAHSH_AUTH =
    R"({"ver":"1.30","client":{"type":"IPH","id":"NAHSH","v":"3000700","name":"NAHSHPROD"},"auth":{"type":"AID","aid":"r0Ot9FLFNAFxijLW"}})";
static const char* VMT_GATE = "https://vmt.eks-prod-euc1.hafas.cloud/bin/mgate.exe";
// key of the EVAG website's own journey planner (vmt.hafas.cloud/index.html?L=vs_evag), read 2026-12-10
static const char* VMT_AUTH =
    R"({"ver":"1.78","client":{"id":"VMT","type":"WEB","name":"webapp","l":"vs_evag","v":10013},"auth":{"type":"AID","aid":"web-evag-ikg6pan2ukdcv695"}})";

static const Provider PROVIDERS[] = {
    // HAFAS keys are unofficial (from the operators' apps, same as hafas-client) and may change.
    {"kvg-kiel", "KVG Kiel", Protocol::HAFAS, "https://nahsh.hafas.cloud/gate",
     NAHSH_AUTH},
    {"svg-sylt", "SVG Sylt", Protocol::HAFAS, "https://nahsh.hafas.cloud/gate", NAHSH_AUTH},  // all of Schleswig-Holstein is NAH.SH
    {"hvv", "HVV Hamburg", Protocol::HAFAS, "https://nahsh.hafas.cloud/gate", NAHSH_AUTH},  // NAH.SH carries Hamburg with realtime
    {"cvag-chemnitz", "CVAG Chemnitz", Protocol::EFA, "https://efa.vvo-online.de/VMSSL3/"},
    {"dvb-dresden", "DVB Dresden", Protocol::EFA, "https://efa.vvo-online.de/VMSSL3/"},  // VVO, same as CVAG
    {"vvo", "VVO Oberelbe", Protocol::EFA, "https://efa.vvo-online.de/VMSSL3/"},  // whole VVO area (Dresden, Pirna, Meißen, …)
    {"vrr", "VRR", Protocol::EFA, "https://efa.vrr.de/vrr/"},
    {"ruhrbahn", "Ruhrbahn Essen", Protocol::EFA, "https://efa.vrr.de/vrr/"},  // part of VRR
    {"rsvg", "RSVG Rhein-Sieg", Protocol::EFA, "https://efa.vrr.de/vrr/"},  // VRR EFA also carries VRS with realtime
    {"kvv", "KVV Karlsruhe", Protocol::EFA, "https://projekte.kvv-efa.de/sl3-alone/"},
    {"evag-erfurt", "EVAG Erfurt", Protocol::HAFAS, VMT_GATE, VMT_AUTH},
    {"jnv-jena", "JNV Jena", Protocol::HAFAS, VMT_GATE, VMT_AUTH},  // VMT covers all of Thuringia
    {"bvg", "BVG Berlin", Protocol::HAFAS, "https://vbb.hafas.cloud/gate",
     R"({"ver":"1.33","ext":"VBB.1","client":{"type":"WEB","id":"VBB","name":"VBB WebApp","l":"vs_webapp_vbb"},"auth":{"type":"AID","aid":"hafas-vbb-webapp"}})"},
};

int providerCount() { return sizeof PROVIDERS / sizeof PROVIDERS[0]; }
const Provider& providerAt(int i) { return PROVIDERS[i >= 0 && i < providerCount() ? i : 0]; }

const Provider& providerById(const char* id) {
  for (const Provider& p : PROVIDERS)
    if (id && !strcmp(p.id, id)) return p;
  return PROVIDERS[0];
}
