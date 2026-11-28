#pragma once
// GENEROITU: tools/build_real_meows.py – älä muokkaa käsin.
// Lähde: CatMeows (Ludovico ym. 2020), https://zenodo.org/records/4008297, CC-BY-NC-4.0.
// Jokainen variantti on yhden oikean maukaisun liikerata (ryhmänsä medoidi).
// Sävel: puolisävelaskelia suhteessa maukaisun mediaanisäveleen.

namespace miau::real
{
// B_ANI01_MC_FN_SIM01_303.wav: harjaus, ryhmässä 22 maukaisua, kesto 0.96 s, mediaani 701 Hz
inline const Key b0Pitch[] = { { 0.000f, -1.000f }, { 0.192f, 1.397f }, { 1.000f, -1.800f } };
inline const Key b0F1[] = { { 0.000f, 1122.026f }, { 1.000f, 1122.026f } };
inline const Key b0F2[] = { { 0.000f, 1622.026f }, { 0.970f, 1622.026f }, { 1.000f, 1753.665f } };
inline const Key b0F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key b0Amp[] = { { 0.000f, 0.000f }, { 0.010f, 0.955f }, { 0.091f, 0.659f }, { 0.172f, 0.693f }, { 0.212f, 0.651f }, { 0.293f, 0.379f }, { 0.384f, 0.503f }, { 0.545f, 0.111f }, { 0.828f, 0.069f }, { 0.909f, 0.108f }, { 1.000f, 0.000f } };
inline const Key b0Mouth[] = { { 0.000f, 0.850f }, { 0.010f, 0.000f }, { 0.242f, 0.000f }, { 0.303f, 0.277f }, { 0.374f, 0.066f }, { 0.545f, 0.680f }, { 0.828f, 0.745f }, { 0.909f, 0.685f }, { 1.000f, 0.850f } };
inline const Key b0Breath[] = { { 0.000f, 0.389f }, { 0.051f, 0.327f }, { 0.101f, 0.385f }, { 0.192f, 0.121f }, { 0.293f, 0.344f }, { 0.465f, 0.160f }, { 0.636f, 0.366f }, { 0.768f, 0.165f }, { 0.869f, 0.200f }, { 0.919f, 0.096f }, { 1.000f, 0.426f } };
// B_IND01_EU_FN_ELI01_201.wav: harjaus, ryhmässä 17 maukaisua, kesto 0.75 s, mediaani 815 Hz
inline const Key b1Pitch[] = { { 0.000f, 1.200f }, { 1.000f, -3.600f } };
inline const Key b1F1[] = { { 0.000f, 1303.846f }, { 1.000f, 1303.846f } };
inline const Key b1F2[] = { { 0.000f, 1803.846f }, { 1.000f, 1803.846f } };
inline const Key b1F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key b1Amp[] = { { 0.000f, 0.000f }, { 0.051f, 0.077f }, { 0.141f, 0.859f }, { 0.212f, 0.993f }, { 0.444f, 0.811f }, { 0.535f, 0.584f }, { 0.626f, 0.685f }, { 0.707f, 0.626f }, { 0.848f, 0.400f }, { 0.939f, 0.070f }, { 0.990f, 0.067f }, { 1.000f, 0.000f } };
inline const Key b1Mouth[] = { { 0.000f, 0.850f }, { 0.101f, 0.000f }, { 0.758f, 0.005f }, { 1.000f, 0.850f } };
inline const Key b1Breath[] = { { 0.000f, 0.426f }, { 0.121f, 0.120f }, { 0.434f, 0.103f }, { 0.515f, 0.200f }, { 0.596f, 0.126f }, { 0.778f, 0.141f }, { 0.828f, 0.225f }, { 0.899f, 0.097f }, { 1.000f, 0.426f } };
// B_MAT01_EU_FN_RIT01_205.wav: harjaus, ryhmässä 16 maukaisua, kesto 0.78 s, mediaani 697 Hz
inline const Key b2Pitch[] = { { 0.000f, -2.754f }, { 0.424f, 1.475f }, { 0.909f, -1.525f }, { 1.000f, -0.400f } };
inline const Key b2F1[] = { { 0.000f, 1115.582f }, { 1.000f, 1115.582f } };
inline const Key b2F2[] = { { 0.000f, 1615.582f }, { 1.000f, 1615.582f } };
inline const Key b2F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key b2Amp[] = { { 0.000f, 0.000f }, { 0.061f, 0.260f }, { 0.253f, 0.384f }, { 0.374f, 0.976f }, { 0.485f, 0.574f }, { 0.525f, 0.552f }, { 0.646f, 0.775f }, { 0.788f, 0.289f }, { 0.899f, 0.210f }, { 1.000f, 0.000f } };
inline const Key b2Mouth[] = { { 0.000f, 0.850f }, { 0.030f, 0.535f }, { 0.131f, 0.345f }, { 0.242f, 0.293f }, { 0.293f, 0.000f }, { 0.707f, 0.000f }, { 0.798f, 0.440f }, { 0.899f, 0.529f }, { 1.000f, 0.850f } };
inline const Key b2Breath[] = { { 0.000f, 0.396f }, { 0.091f, 0.247f }, { 0.253f, 0.421f }, { 0.434f, 0.204f }, { 0.475f, 0.279f }, { 0.525f, 0.197f }, { 0.566f, 0.277f }, { 0.646f, 0.100f }, { 0.768f, 0.346f }, { 0.818f, 0.255f }, { 0.859f, 0.323f }, { 0.909f, 0.237f }, { 1.000f, 0.426f } };
// B_CAN01_EU_FN_GIA01_210.wav: harjaus, ryhmässä 12 maukaisua, kesto 0.52 s, mediaani 621 Hz
inline const Key b3Pitch[] = { { 0.000f, -2.907f }, { 0.404f, 1.292f }, { 1.000f, -1.308f } };
inline const Key b3F1[] = { { 0.000f, 993.854f }, { 1.000f, 993.854f } };
inline const Key b3F2[] = { { 0.000f, 1493.854f }, { 1.000f, 1493.854f } };
inline const Key b3F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key b3Amp[] = { { 0.000f, 0.000f }, { 0.010f, 0.526f }, { 0.283f, 0.385f }, { 0.434f, 0.795f }, { 0.576f, 0.993f }, { 0.788f, 0.646f }, { 0.990f, 0.462f }, { 1.000f, 0.000f } };
inline const Key b3Mouth[] = { { 0.000f, 0.850f }, { 0.010f, 0.046f }, { 0.273f, 0.267f }, { 0.354f, 0.000f }, { 0.879f, 0.000f }, { 0.960f, 0.102f }, { 1.000f, 0.850f } };
inline const Key b3Breath[] = { { 0.000f, 0.380f }, { 0.232f, 0.259f }, { 0.323f, 0.306f }, { 0.374f, 0.204f }, { 0.556f, 0.149f }, { 0.667f, 0.369f }, { 0.838f, 0.157f }, { 0.939f, 0.406f }, { 1.000f, 0.426f } };

// F_SPI01_EU_MN_NAI01_101.wav: ruoka, ryhmässä 20 maukaisua, kesto 0.59 s, mediaani 570 Hz
inline const Key f0Pitch[] = { { 0.000f, -0.100f }, { 0.354f, 0.335f }, { 0.586f, 0.097f }, { 0.879f, -1.795f }, { 1.000f, -1.310f } };
inline const Key f0F1[] = { { 0.000f, 975.679f }, { 0.364f, 1122.902f }, { 0.596f, 1021.417f }, { 0.677f, 911.368f }, { 1.000f, 911.368f } };
inline const Key f0F2[] = { { 0.000f, 1781.840f }, { 0.061f, 1499.420f }, { 0.364f, 1741.535f }, { 0.616f, 1699.144f }, { 1.000f, 1499.987f } };
inline const Key f0F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key f0Amp[] = { { 0.000f, 0.000f }, { 0.010f, 0.822f }, { 0.091f, 0.981f }, { 0.263f, 0.591f }, { 0.313f, 0.576f }, { 0.404f, 0.668f }, { 0.727f, 0.226f }, { 0.990f, 0.068f }, { 1.000f, 0.000f } };
inline const Key f0Mouth[] = { { 0.000f, 0.850f }, { 0.010f, 0.000f }, { 0.465f, 0.005f }, { 0.737f, 0.520f }, { 0.990f, 0.746f }, { 1.000f, 0.850f } };
inline const Key f0Breath[] = { { 0.000f, 0.426f }, { 0.131f, 0.136f }, { 0.273f, 0.147f }, { 0.354f, 0.303f }, { 0.576f, 0.089f }, { 0.697f, 0.385f }, { 0.768f, 0.195f }, { 1.000f, 0.426f } };
// F_IND01_EU_FN_ELI01_301.wav: ruoka, ryhmässä 20 maukaisua, kesto 0.60 s, mediaani 792 Hz
inline const Key f1Pitch[] = { { 0.000f, 1.000f }, { 0.101f, -1.400f }, { 0.263f, 0.250f }, { 0.343f, -0.048f }, { 0.545f, 0.493f }, { 0.929f, -0.985f }, { 1.000f, 0.454f } };
inline const Key f1F1[] = { { 0.000f, 1266.728f }, { 1.000f, 1266.728f } };
inline const Key f1F2[] = { { 0.000f, 1766.728f }, { 1.000f, 1766.728f } };
inline const Key f1F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key f1Amp[] = { { 0.000f, 0.000f }, { 0.061f, 0.123f }, { 0.202f, 0.860f }, { 0.242f, 0.857f }, { 0.333f, 0.564f }, { 0.465f, 0.995f }, { 0.657f, 0.767f }, { 0.768f, 0.829f }, { 0.828f, 0.786f }, { 1.000f, 0.000f } };
inline const Key f1Mouth[] = { { 0.000f, 0.850f }, { 0.141f, 0.000f }, { 0.889f, 0.004f }, { 1.000f, 0.850f } };
inline const Key f1Breath[] = { { 0.000f, 0.426f }, { 0.232f, 0.100f }, { 0.343f, 0.169f }, { 0.444f, 0.085f }, { 0.828f, 0.165f }, { 1.000f, 0.424f } };
// F_BAC01_MC_MN_SIM01_102.wav: ruoka, ryhmässä 17 maukaisua, kesto 0.43 s, mediaani 778 Hz
inline const Key f2Pitch[] = { { 0.000f, -1.575f }, { 0.131f, 0.080f }, { 0.273f, -0.225f }, { 0.768f, 0.379f }, { 0.889f, -1.018f }, { 1.000f, 0.549f } };
inline const Key f2F1[] = { { 0.000f, 1244.966f }, { 1.000f, 1244.966f } };
inline const Key f2F2[] = { { 0.000f, 1744.966f }, { 1.000f, 1744.966f } };
inline const Key f2F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key f2Amp[] = { { 0.000f, 0.000f }, { 0.010f, 0.554f }, { 0.101f, 0.474f }, { 0.202f, 0.498f }, { 0.354f, 0.733f }, { 0.616f, 0.994f }, { 0.707f, 0.798f }, { 0.828f, 0.131f }, { 0.909f, 0.026f }, { 1.000f, 0.000f } };
inline const Key f2Mouth[] = { { 0.000f, 0.850f }, { 0.010f, 0.002f }, { 0.121f, 0.129f }, { 0.263f, 0.000f }, { 0.747f, 0.000f }, { 0.828f, 0.649f }, { 0.909f, 0.811f }, { 1.000f, 0.850f } };
inline const Key f2Breath[] = { { 0.000f, 0.425f }, { 0.081f, 0.417f }, { 0.141f, 0.286f }, { 0.232f, 0.243f }, { 0.333f, 0.328f }, { 0.495f, 0.331f }, { 0.707f, 0.088f }, { 0.768f, 0.109f }, { 0.828f, 0.323f }, { 0.869f, 0.287f }, { 0.929f, 0.413f }, { 1.000f, 0.426f } };
// F_BAC01_MC_MN_SIM01_202.wav: ruoka, ryhmässä 7 maukaisua, kesto 0.39 s, mediaani 625 Hz
inline const Key f3Pitch[] = { { 0.000f, -2.185f }, { 0.677f, 1.996f }, { 1.000f, 0.353f } };
inline const Key f3F1[] = { { 0.000f, 999.612f }, { 1.000f, 999.612f } };
inline const Key f3F2[] = { { 0.000f, 1499.612f }, { 1.000f, 1499.612f } };
inline const Key f3F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key f3Amp[] = { { 0.000f, 0.000f }, { 0.374f, 0.141f }, { 0.525f, 0.103f }, { 0.747f, 0.991f }, { 0.848f, 0.803f }, { 1.000f, 0.000f } };
inline const Key f3Mouth[] = { { 0.000f, 0.850f }, { 0.374f, 0.635f }, { 0.515f, 0.707f }, { 0.626f, 0.000f }, { 0.899f, 0.000f }, { 1.000f, 0.850f } };
inline const Key f3Breath[] = { { 0.000f, 0.415f }, { 0.475f, 0.108f }, { 0.535f, 0.358f }, { 0.606f, 0.258f }, { 0.687f, 0.373f }, { 0.798f, 0.229f }, { 0.919f, 0.395f }, { 1.000f, 0.412f } };

// I_DAK01_MC_FN_SIM01_112.wav: yksin, ryhmässä 63 maukaisua, kesto 0.62 s, mediaani 452 Hz
inline const Key i0Pitch[] = { { 0.000f, 0.000f }, { 0.364f, 0.559f }, { 1.000f, -1.200f } };
inline const Key i0F1[] = { { 0.000f, 926.531f }, { 1.000f, 867.070f } };
inline const Key i0F2[] = { { 0.000f, 1789.710f }, { 0.111f, 1809.490f }, { 0.242f, 1399.902f }, { 0.616f, 1407.459f }, { 0.879f, 1599.636f }, { 1.000f, 1570.562f } };
inline const Key i0F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key i0Amp[] = { { 0.000f, 0.000f }, { 0.010f, 0.435f }, { 0.071f, 0.678f }, { 0.313f, 0.990f }, { 0.475f, 0.536f }, { 0.576f, 0.440f }, { 0.747f, 0.477f }, { 1.000f, 0.000f } };
inline const Key i0Mouth[] = { { 0.000f, 0.850f }, { 0.040f, 0.000f }, { 0.455f, 0.000f }, { 0.586f, 0.178f }, { 0.727f, 0.094f }, { 1.000f, 0.850f } };
inline const Key i0Breath[] = { { 0.000f, 0.398f }, { 0.111f, 0.285f }, { 0.162f, 0.352f }, { 0.354f, 0.161f }, { 0.434f, 0.282f }, { 0.687f, 0.112f }, { 0.859f, 0.143f }, { 1.000f, 0.426f } };
// I_BLE01_EU_FN_DEL01_304.wav: yksin, ryhmässä 58 maukaisua, kesto 0.71 s, mediaani 658 Hz
inline const Key i1Pitch[] = { { 0.000f, 1.943f }, { 0.798f, -0.614f }, { 1.000f, -3.780f } };
inline const Key i1F1[] = { { 0.000f, 1052.952f }, { 1.000f, 1052.952f } };
inline const Key i1F2[] = { { 0.000f, 1552.952f }, { 1.000f, 1552.952f } };
inline const Key i1F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key i1Amp[] = { { 0.000f, 0.000f }, { 0.010f, 0.614f }, { 0.121f, 0.686f }, { 0.222f, 0.971f }, { 0.384f, 0.205f }, { 0.778f, 0.013f }, { 1.000f, 0.000f } };
inline const Key i1Mouth[] = { { 0.000f, 0.850f }, { 0.010f, 0.000f }, { 0.303f, 0.006f }, { 0.404f, 0.568f }, { 0.778f, 0.830f }, { 1.000f, 0.850f } };
inline const Key i1Breath[] = { { 0.000f, 0.407f }, { 0.111f, 0.177f }, { 0.192f, 0.333f }, { 0.263f, 0.127f }, { 0.323f, 0.191f }, { 0.414f, 0.085f }, { 0.697f, 0.093f }, { 0.828f, 0.212f }, { 0.879f, 0.370f }, { 1.000f, 0.349f } };
// I_CLE01_EU_FN_FER01_113.wav: yksin, ryhmässä 41 maukaisua, kesto 0.65 s, mediaani 394 Hz
inline const Key i2Pitch[] = { { 0.000f, 1.200f }, { 0.909f, -1.196f }, { 1.000f, -0.752f } };
inline const Key i2F1[] = { { 0.000f, 818.482f }, { 0.788f, 755.756f }, { 1.000f, 681.168f } };
inline const Key i2F2[] = { { 0.000f, 1686.288f }, { 0.111f, 1668.204f }, { 0.202f, 1334.573f }, { 1.000f, 1181.168f } };
inline const Key i2F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key i2Amp[] = { { 0.000f, 0.000f }, { 0.010f, 0.172f }, { 0.162f, 0.384f }, { 0.303f, 0.982f }, { 0.455f, 0.539f }, { 0.515f, 0.489f }, { 0.687f, 0.575f }, { 0.798f, 0.202f }, { 1.000f, 0.000f } };
inline const Key i2Mouth[] = { { 0.000f, 0.850f }, { 0.010f, 0.587f }, { 0.141f, 0.342f }, { 0.202f, 0.000f }, { 0.444f, 0.003f }, { 0.515f, 0.101f }, { 0.697f, 0.000f }, { 0.798f, 0.542f }, { 1.000f, 0.850f } };
inline const Key i2Breath[] = { { 0.000f, 0.424f }, { 0.121f, 0.183f }, { 0.212f, 0.348f }, { 0.283f, 0.170f }, { 0.475f, 0.113f }, { 0.545f, 0.230f }, { 0.707f, 0.085f }, { 0.818f, 0.105f }, { 0.949f, 0.366f }, { 1.000f, 0.343f } };
// I_BLE01_EU_FN_DEL01_109.wav: yksin, ryhmässä 26 maukaisua, kesto 0.85 s, mediaani 677 Hz
inline const Key i3Pitch[] = { { 0.000f, 4.500f }, { 1.000f, -5.286f } };
inline const Key i3F1[] = { { 0.000f, 1083.806f }, { 1.000f, 1083.806f } };
inline const Key i3F2[] = { { 0.000f, 1737.304f }, { 0.111f, 1787.134f }, { 0.202f, 2053.595f }, { 0.303f, 1583.806f }, { 1.000f, 1583.806f } };
inline const Key i3F3[] = { { 0.000f, 3700.000f }, { 1.000f, 3700.000f } };
inline const Key i3Amp[] = { { 0.000f, 0.000f }, { 0.091f, 0.139f }, { 0.182f, 0.490f }, { 0.253f, 0.577f }, { 0.323f, 0.497f }, { 0.434f, 0.615f }, { 0.515f, 0.940f }, { 0.636f, 0.168f }, { 0.758f, 0.073f }, { 1.000f, 0.000f } };
inline const Key i3Mouth[] = { { 0.000f, 0.850f }, { 0.232f, 0.000f }, { 0.323f, 0.089f }, { 0.374f, 0.000f }, { 0.566f, 0.000f }, { 0.657f, 0.640f }, { 1.000f, 0.850f } };
inline const Key i3Breath[] = { { 0.000f, 0.426f }, { 0.071f, 0.294f }, { 0.131f, 0.426f }, { 0.424f, 0.408f }, { 0.545f, 0.170f }, { 0.596f, 0.213f }, { 0.677f, 0.101f }, { 0.808f, 0.116f }, { 0.869f, 0.273f }, { 0.919f, 0.184f }, { 1.000f, 0.423f } };

// tilanne (B/F/I), kesto, mediaanisävel (MIDI), pitoalueen keskikohta ja leveys
struct Variant { char context; float dur, refNote, holdPos, holdLen; Track pitch, f1, f2, f3, amp, mouth, breath; };
inline const Variant variants[] = {
    { 'B', 0.960f, 77.07f, 0.126f, 0.232f, track (b0Pitch), track (b0F1), track (b0F2), track (b0F3), track (b0Amp), track (b0Mouth), track (b0Breath) }, // harjaus
    { 'B', 0.750f, 79.67f, 0.313f, 0.404f, track (b1Pitch), track (b1F1), track (b1F2), track (b1F3), track (b1Amp), track (b1Mouth), track (b1Breath) }, // harjaus
    { 'B', 0.780f, 76.97f, 0.384f, 0.182f, track (b2Pitch), track (b2F1), track (b2F2), track (b2F3), track (b2Amp), track (b2Mouth), track (b2Breath) }, // harjaus
    { 'B', 0.520f, 74.97f, 0.596f, 0.465f, track (b3Pitch), track (b3F1), track (b3F2), track (b3F3), track (b3Amp), track (b3Mouth), track (b3Breath) }, // harjaus
    { 'F', 0.590f, 73.47f, 0.136f, 0.253f, track (f0Pitch), track (f0F1), track (f0F2), track (f0F3), track (f0Amp), track (f0Mouth), track (f0Breath) }, // ruoka
    { 'F', 0.600f, 79.17f, 0.611f, 0.515f, track (f1Pitch), track (f1F1), track (f1F2), track (f1F3), track (f1Amp), track (f1Mouth), track (f1Breath) }, // ruoka
    { 'F', 0.430f, 78.87f, 0.520f, 0.455f, track (f2Pitch), track (f2F1), track (f2F2), track (f2F3), track (f2Amp), track (f2Mouth), track (f2Breath) }, // ruoka
    { 'F', 0.390f, 75.07f, 0.763f, 0.253f, track (f3Pitch), track (f3F1), track (f3F2), track (f3F3), track (f3Amp), track (f3Mouth), track (f3Breath) }, // ruoka
    { 'I', 0.620f, 69.47f, 0.242f, 0.384f, track (i0Pitch), track (i0F1), track (i0F2), track (i0F3), track (i0Amp), track (i0Mouth), track (i0Breath) }, // yksin
    { 'I', 0.710f, 75.97f, 0.152f, 0.283f, track (i1Pitch), track (i1F1), track (i1F2), track (i1F3), track (i1Amp), track (i1Mouth), track (i1Breath) }, // yksin
    { 'I', 0.650f, 67.07f, 0.313f, 0.222f, track (i2Pitch), track (i2F1), track (i2F2), track (i2F3), track (i2Amp), track (i2Mouth), track (i2Breath) }, // yksin
    { 'I', 0.850f, 76.47f, 0.470f, 0.192f, track (i3Pitch), track (i3F1), track (i3F2), track (i3F3), track (i3Amp), track (i3Mouth), track (i3Breath) }, // yksin
};
inline constexpr int numVariants = 12;
} // namespace miau::real
