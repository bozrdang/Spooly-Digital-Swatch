#pragma once
#include <cstring>
#include "manufacturer_logo_data.h"

// Exact normalized manufacturer-name matching. No network fetching or image
// decoding on the device, and no dependence on the size of the spool library.
namespace manufacturer_logos {
struct Logo {
  const lv_img_dsc_t *large, *medium, *small;
};
static const Logo logos[] = {
  {&bambu_large, &bambu_medium, &bambu_small},
  {&elegoo_large, &elegoo_medium, &elegoo_small},
  {&esun_large, &esun_medium, &esun_small},
  {&sunlu_large, &sunlu_medium, &sunlu_small},
  {&polymaker_large, &polymaker_medium, &polymaker_small},
  {&overture_large, &overture_medium, &overture_small},
  {&creality_large, &creality_medium, &creality_small},
  {&prusament_large, &prusament_medium, &prusament_small},
  {&anycubic_large, &anycubic_medium, &anycubic_small},
  {&flashforge_large, &flashforge_medium, &flashforge_small},
  {&jayo_large, &jayo_medium, &jayo_small},
  {&tinmorry_large, &tinmorry_medium, &tinmorry_small},
  {&inland_large, &inland_medium, &inland_small},
  {&isanmate_large, &isanmate_medium, &isanmate_small},
  {&fuel3d_large, &fuel3d_medium, &fuel3d_small},
  {&amolen_large, &amolen_medium, &amolen_small},
  {&atomicfilament_large, &atomicfilament_medium, &atomicfilament_small},
  {&cookiecad_large, &cookiecad_medium, &cookiecad_small},
  {&eryone_large, &eryone_medium, &eryone_small},
  {&filacube_large, &filacube_medium, &filacube_small},
  {&filazoo_large, &filazoo_medium, &filazoo_small},
  {&geeetech_large, &geeetech_medium, &geeetech_small},
  {&hatchbox_large, &hatchbox_medium, &hatchbox_small},
  {&insignia_large, &insignia_medium, &insignia_small},
  {&kingroon_large, &kingroon_medium, &kingroon_small},
  {&matterhackers_large, &matterhackers_medium, &matterhackers_small},
  {&nobufil_large, &nobufil_medium, &nobufil_small},
  {&panchroma_large, &panchroma_medium, &panchroma_small},
  {&protopasta_large, &protopasta_medium, &protopasta_small},
  {&sirayatech_large, &sirayatech_medium, &sirayatech_small},
  {&snapmaker_large, &snapmaker_medium, &snapmaker_small},
  {&tecbears_large, &tecbears_medium, &tecbears_small}
};
inline const Logo *lookup(const char *name) {
  if (!name || !*name) return nullptr;
  char normalized[64];
  unsigned n=0;
  for (const unsigned char *p=reinterpret_cast<const unsigned char *>(name); *p; ++p) {
    unsigned char c=*p;
    if (c>='A' && c<='Z') c+='a'-'A';
    if ((c>='a' && c<='z') || (c>='0' && c<='9')) {
      if (n+1>=sizeof(normalized)) return nullptr;
      normalized[n++]=char(c);
    } else if (c!=' ' && c!='-' && c!='_' && c!='.' && c!='\t') {
      // Do not accidentally match an unrelated brand containing other symbols.
      return nullptr;
    }
  }
  normalized[n]='\0';
  struct Alias {const char *key; unsigned index;};
  static constexpr Alias aliases[]={
    {"bambulab",0}, {"bambu",0},
    {"elegoo",1}, {"esun",2}, {"sunlu",3}, {"polymaker",4},
    {"overture",5},{"overture3d",5},
    {"creality",6},{"creality3d",6},
    {"prusament",7},{"prusa",7},{"prusaresearch",7},
    {"anycubic",8},{"flashforge",9},
    {"jayo",10},{"jayo3d",10},{"tinmorry",11},{"inland",12},{"inland3d",12},
    {"isanmate",13},{"3dfuel",14},{"amolen",15},
    {"atomic",16},{"atomicfilament",16},
    {"cookiecad",17},
    {"eryone",18},{"eryone3d",18},
    {"filacube",19},
    {"filazoo",20},
    {"geeetech",21},{"geeetech3d",21},
    {"hatchbox",22},{"hatchbox3d",22},
    {"insignia",23},
    {"kingroon",24},{"kingroon3d",24},
    {"matterhackers",25},
    {"nobufil",26},
    {"panchroma",27},{"polymakerpanchroma",27},{"panchromabypolymaker",27},
    {"protopasta",28},
    {"sirayatech",29},
    {"snapmaker",30},
    {"tecbears",31}
  };
  for (auto &a:aliases) if (std::strcmp(a.key,normalized)==0) return &logos[a.index];
  return nullptr;
}
inline const lv_img_dsc_t *fit(const Logo *logo,int maxWidth,int maxHeight) {
  if (!logo) return nullptr;
  if (logo->large->header.w<=maxWidth && logo->large->header.h<=maxHeight) return logo->large;
  if (logo->medium->header.w<=maxWidth && logo->medium->header.h<=maxHeight) return logo->medium;
  if (logo->small->header.w<=maxWidth && logo->small->header.h<=maxHeight) return logo->small;
  return nullptr;
}
}
