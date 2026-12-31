# Manufacturer marks

These monochrome, transparent alpha-mask assets are intended only to identify
filament manufacturers in a personal Spooly display. The trademarks and
artwork belong to their respective owners; no affiliation or endorsement is
claimed. The project license for the code does not grant rights to the marks.

The alpha masks were prepared from the following publicly displayed brand
artwork. Transparent backgrounds and equivalent white ink make them readable
on the brown cards. For Polymaker and Flashforge the wordmark portion is used
for legibility. Prusament is the wordmark on the official product-packaging
image, rectified and isolated rather than a new or traced design.

| Mark | Source |
| --- | --- |
| Bambu Lab | User-supplied angled `plate_6.png` wordmark, horizontal lettering flattened with image generation, with the straight-divider emblem retained from the preceding Bambu Lab asset; converted to a white alpha mask |
| ELEGOO | [3D-Xpress ELEGOO brand mark](https://3d-xpress.de/ELEGOO-Centauri-Carbon-2-Blower-Fan-Assembly_1) |
| eSUN | [eSUN brand assets on Brandfetch](https://brandfetch.com/esun3dstore.com) |
| SUNLU | [SUNLU store](https://store.sunlu.com/collections/silk-pla) |
| Polymaker | [Polymaker collection brand artwork](https://spack.au/collections/polymaker%E2%84%A2) |
| Overture | [Overture 3D store](https://overture3d.com/) |
| Creality | [Creality brand art on distributor product page](https://www.despec-benelux.com/fr_FR/p/k2-pro-ptfe-tube-tube-connector-creality-3d-acccessory/122719/) |
| Prusament | [Prusament official ASA product image](https://www.prusa3d.com/product/prusament-asa-signal-white-850g/?country=GB&currency=gbp) |
| Anycubic | User-supplied `Logo-Anycubic.webp` angular wordmark, converted to a white alpha mask |
| Flashforge | [Flashforge official EU store](https://eu.flashforge.com/) |
| JAYO | [3ddruckboss JAYO brand artwork](https://3ddruckboss.de/collections/jayo-filament) |
| Tinmorry | User-supplied `tinmorry.webp` replacement artwork, symbol and wordmark |
| Inland | User-supplied `download.webp` wordmark |
| iSANMATE | [Official store logo](https://isanmate.store/) |
| 3D-Fuel | [Official 3D-Fuel logo](https://www.3dfuel.com/blogs/news/pctg-vs-petg) (wordmark portion) |
| Amolen | [Official Amolen logo](https://www.amolen.com/) (mark and wordmark, without tagline) |
| Atomic Filament | User-supplied `atomic filament.webp` converted to a white alpha mask |
| Cookiecad | User-supplied `Cookiecad.webp` converted to a white alpha mask |
| ERYONE | User-supplied `eryone.webp` converted to a white alpha mask |
| FilaCube | User-supplied `filacube.webp` converted to a white alpha mask |
| FilaZoo | User-supplied `Filazoo.webp` converted to a white alpha mask |
| Geeetech | User-supplied `geeetech.webp` converted to a white alpha mask |
| HATCHBOX | User-supplied `hatchbox.webp` converted to a white alpha mask |
| Insignia | User-supplied `insignia.webp` converted to a white alpha mask |
| Kingroon | User-supplied `kingroon.webp` converted to a white alpha mask |
| MatterHackers | User-supplied `matterhackers.webp` converted to a white alpha mask |
| Nobufil | User-supplied `nobufil.png` converted to a white alpha mask |
| Panchroma | User-supplied `panchroma.webp` converted to a white alpha mask |
| Protopasta | User-supplied `protopasta.webp` converted to a white alpha mask |
| Siraya Tech | User-supplied `siraya tech.webp` converted to a white alpha mask |
| Snapmaker | User-supplied `snapmaker.webp` converted to a white alpha mask |
| TECBEARS | User-supplied `tecbears.webp` converted to a white alpha mask |

The 17 supplied ha.36 images are embedded as cropped transparent masks;
for HATCHBOX the cube linework is preserved while removing its dark fill.
The generated sizing tiers use the individually approved optical heights
for the main lettering and keep the native aspect ratio of each mark.

To add a new brand, prepare a white PNG with alpha, add its basename to
`tools/build_manufacturer_logos.py`, regenerate `manufacturer_logo_data.h`
using Pillow, then add an entry and exact normalized aliases to
`manufacturer_logos.h`. Unknown manufacturers continue to show their names.
