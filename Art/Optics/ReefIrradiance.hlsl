// Broad diffuse sky irradiance returned by the surrounding water, evaluated in the same
// optical field as the direct caustics. The substrate and vegetation still occlude the key.
float3 rawAlbedo=saturate(pigment/float3(GARDEN_R,GARDEN_G,GARDEN_B));
float skylobe=.44+.56*saturate(.55+.60*dot(normalize(N),normalize(float3(-.26,-.46,.85))));
float openWater=(.71+.29*lerp(.7,lightmap.a,inside))*(.73+.27*exposed);
// Directional specular reflection travels across the wet scales as the animal banks.
float3 Hwet=normalize(normalize(Eye-P)+toLight+float3(0.,0.,.0001));
float facet=saturate(dot(normalize(N),Hwet));
float glint=(.66*pow(facet,48.)+.22*pow(facet,13.))*facing*exposed;
colour+=WET_SPECULAR_SCALE*glint*(.42+.82*focus)*(.30+.70*sqrt(saturate(dot(rawAlbedo,float3(.25,.55,.20)))))*float3(.89,.97,1.);
float altitude=exp(-max(0.,220.-P.z)*.00135);
colour+=GARDEN_STRENGTH*skylobe*openWater*altitude*pow(max(rawAlbedo,0.),.72)*float3(1.38,.96,.85);
