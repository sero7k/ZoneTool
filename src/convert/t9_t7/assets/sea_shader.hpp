#pragma once

namespace zonetool::t9::converter::t7::sea
{
	inline constexpr std::string_view pixel_shader = R"(
float4 waveTiles; // world units to the uv of each wave map
float4 waveFrames; // frames a second of each wave map, frame count
float4 waveRanges; // slope at the end of each wave map
float4 waterBody; // share of the sky light, share of the foam detail
float4 foamTint; // and whether the plane has foam
float4 roughness; // reflection, two highlights, share of the reflection
float4 highlights; // two weights, mirror at the horizon, open sky for the view angle
float4 roughDistance;
float4 foamScroll[4]; // velocity, share, tiles per unit
float4 unused[30]; // the materials keep the size of the stock buffer

cbuffer PerSceneConsts : register(b1)
{
	float4 eyeOffset : packoffset(c24);
	float4 gameTime : packoffset(c69);
	float4 relHDRExposure : packoffset(c85);
};

cbuffer LightingGlobals : register(b2)
{
	float3 fogSunDirection : packoffset(c7.y);
	float fogSunStrength : packoffset(c8.z);
	float hazePhase : packoffset(c8.w);
	float fogExtinction : packoffset(c9.z);
	float fogInScatter : packoffset(c9.w);
	float3 fogRayleigh : packoffset(c10);
	float hazeStart : packoffset(c10.w);
	float3 fogMie : packoffset(c11);
	float hazeFade : packoffset(c11.w);
	float3 fogDensity : packoffset(c12);
	float fogBlend : packoffset(c13.w);
	float2 fogDistanceOffset : packoffset(c14.z);
	float2 fogDistanceScale : packoffset(c15);
	float2 fogHeightScale : packoffset(c15.z);
	float2 fogCameraDensity : packoffset(c16);
	float3 sunDirection : packoffset(c17);
	float splitDepthOffset : packoffset(c17.w);
	float3 sunColor : packoffset(c18);
	float probeExposure : packoffset(c19);
	float4 splits[3] : packoffset(c20);
	int splitArrayOffset : packoffset(c26.y);
	float2 treeTiles : packoffset(c27);
	float treeTexelSize : packoffset(c27.z);
	float treeSpan : packoffset(c27.w);
	float4 offsetToPin[4] : packoffset(c28);
	float treeRootScale : packoffset(c32);
	uint treeRoot : packoffset(c32.y);
	float4 lightVolume[3] : packoffset(c35);
};

SamplerState pointSampler : register(s0);
SamplerState colorSampler : register(s1);
SamplerState linearSampler : register(s2);
SamplerState normalSampler : register(s3);
SamplerState clampSampler : register(s4);
SamplerState tileSampler : register(s7);
SamplerComparisonState shadowSampler : register(s13);
Texture2D foamMaps : register(t0); // three layers and the detail
TextureCubeArray<float3> probeCubes : register(t8);
Texture2DArray<float> sunShadows : register(t13);
Texture3D<float3> lightX : register(t17);
Texture3D<float3> lightY : register(t18);
Texture3D<float3> lightZ : register(t19);
Texture2DArray<float2> longWaves : register(t21);
Texture2DArray<float2> middleWaves : register(t22);
StructuredBuffer<uint> shadowTree : register(t23);
Texture2DArray<float2> shortWaves : register(t24);
Texture2D foamRamps : register(t25); // upper half: shares of the layers, lower half: color
Texture2DArray<float> clearShadows : register(t31);

static const float pi = 3.14159265;

float2 get_slope(Texture2DArray<float2> waves, float2 position, float tiles, float rate, float range)
{
	const float2 uv = position * tiles;
	const float2 dx = ddx(uv);
	const float2 dy = ddy(uv);
	const float frame = fmod(gameTime.w * rate, waveFrames.w);
	const float next = fmod(floor(frame) + 1.0, waveFrames.w);
	const float2 slope = lerp(waves.SampleGrad(normalSampler, float3(uv, floor(frame)), dx, dy), waves.SampleGrad(normalSampler, float3(uv, next), dx, dy), frac(frame));
	return (slope * 2.0 - 1.0) * range;
}

float3 get_ambient(float3 offset, float3 normal)
{
	const float3 cell = saturate((offset - lightVolume[0].xyz) * float3(lightVolume[0].w, lightVolume[1].xy) + 0.5);
	const float3 position = cell * float3(lightVolume[1].zw, lightVolume[2].x) + lightVolume[2].yzw;
	const float3 lower = normal > 0.0 ? 0.0 : 0.5;
	const float3 share = lightX.SampleLevel(clampSampler, position + float3(0.0, 0.0, lower.x), 0.0) * normal.x * normal.x
		+ lightY.SampleLevel(clampSampler, position + float3(0.0, 0.0, lower.y), 0.0) * normal.y * normal.y
		+ lightZ.SampleLevel(clampSampler, position + float3(0.0, 0.0, lower.z), 0.0) * normal.z * normal.z;
	return share * probeCubes.SampleLevel(linearSampler, float4(normal, 0.0), 6.0) * probeExposure;
}

float get_tree_depth(float2 pin)
{
	const float2 tile = clamp(pin * float2(1.0, -1.0) / (treeTexelSize * 128.0) + treeTiles * 0.5, 0.0, treeTiles - 0.0078125);
	const float2 root = floor(tile * treeRootScale);
	uint node = treeRoot + (uint)(root.y * treeTiles.x * treeRootScale + root.x);
	uint data = shadowTree[node];
	if (data & 0x40000000)
	{
		return asfloat(data << 2);
	}

	node += data & 0x01FFFFFF;
	const uint2 texel = (uint2)(frac(tile * (float)(data >> 25)) * 128.0);
	data = shadowTree[node];
	[unroll] for (uint level = 0; level < 5; level++)
	{
		if (!(data & 0xC0000000))
		{
			const uint2 side = texel >> (6 - level) & 1;
			if (level < 2)
			{
				const uint row = side.y ? data : shadowTree[node + 1];
				node += (side.x ? row >> 13 : row) & 0x1FFF;
			}
			else
			{
				node += (data | 0x40000000) >> ((side.x | side.y << 1) * 10) & 0x3FF;
			}

			data = shadowTree[node];
		}
	}

	if (data & 0xC0000000)
	{
		const uint slope = data & 0x80000000 ? shadowTree[node + 1] : 0;
		return asfloat(data << 2) + pin.x * f16tof32(slope >> 16) + pin.y * f16tof32(slope & 0xFFFF);
	}

	const uint2 cell = texel & 3;
	const float share = data & 0x20000000 ? (shadowTree[node + 1 + cell.y] >> (cell.x * 8) & 0xFF) / 255.0 : (shadowTree[node + 1 + cell.y * 2 + (cell.x >> 1)] >> ((cell.x & 1) * 16) & 0xFFFF) / 65535.0;
	return ((data >> 15 & 0x3FFF) / 16383.0 + share * (data & 0x7FFF) / 32767.0) * treeSpan;
}

float get_sun_share(float3 offset, float2 pixel)
{
	const float3 pin = offset.x * offsetToPin[0].xyz + offset.y * offsetToPin[1].xyz + offset.z * offsetToPin[2].xyz + offsetToPin[3].xyz;
	const float depth = 1.0 - (pin.z - splitDepthOffset) / 16384.0;
	int split = 3;
	[unroll] for (int i = 2; i >= 0; i--)
	{
		const float2 side = abs(pin.xy - splits[i].xy) * splits[i].z;
		split = max(side.x, side.y) < 1.0 ? i : split;
	}

	if (split == 3 || depth != saturate(depth))
	{
		return get_tree_depth(pin.xy) < pin.z - 2.0 * treeTexelSize ? 0.0 : 1.0;
	}

	const float2 center = (pin.xy - splits[split].xy) * splits[split].z * float2(0.5, -0.5) + 0.5;
	const float turn = frac(52.9829189 * frac(dot(pixel, float2(0.06711056, 0.00583715)))) * 2.0 * pi;
	float light = 0.0;
	[unroll] for (int tap = 0; tap < 8; tap++)
	{
		const float angle = turn + tap * 2.39996323;
		const float3 uv = float3(center + float2(cos(angle), sin(angle)) * sqrt((tap + 0.5) / 8.0) * splits[split].w, splitArrayOffset + split);
		light += saturate(sunShadows.SampleCmpLevelZero(shadowSampler, uv, depth) + clearShadows.SampleLevel(pointSampler, uv, 0.0) - 1.0) / 8.0;
	}

	return light * light * light;
}

float get_highlight(float alpha, float nh, float nl, float nv) // GGX with the height-correlated Smith term
{
	const float a2 = alpha * alpha;
	const float d = (nh * a2 - nh) * nh + 1.0;
	return a2 / (2.0 * pi * d * d * (nl * sqrt((nv - nv * a2) * nv + a2) + nv * sqrt((nl - nl * a2) * nl + a2)));
}

float get_fresnel(float angle)
{
	return 0.02 + 0.98 * pow(1.0 - angle, 5.0);
}

float3 add_fog(float3 color, float3 offset, float3 view, float distance)
{
	if (fogExtinction <= 0.0)
	{
		return color;
	}

	const float2 height = fogHeightScale * offset.z;
	const float2 path = (distance * fogDistanceScale + fogDistanceOffset) * fogCameraDensity * (abs(offset.z) > 0.01 ? (1.0 - exp(-height)) / height : 1.0);
	const float3 passed = saturate(1.0 + fogExtinction * (lerp(exp2(fogDensity * path.x), exp2(fogDensity * path.y), fogBlend) - 1.0));
	const float to_sun = dot(fogSunDirection, -view);
	const float side = saturate(to_sun);
	const float mie = (1.0 - hazePhase * hazePhase) / (4.0 * pi * pow(1.0 - hazePhase * to_sun, 2.0)) * saturate((distance - hazeStart) * hazeFade);
	const float rayleigh = 1.0 + fogSunStrength * ((1.0 + side * side) * 3.0 / (16.0 * pi) - 1.0);
	return color * passed + (1.0 - passed) * (fogMie * mie + fogRayleigh * rayleigh) * fogInScatter;
}

float2 get_foam(float amount, float2 position) // cover and brightness
{
	const float4 share = foamRamps.SampleLevel(clampSampler, float2(amount, 0.25), 0.0);
	float cover = share.w;
	cover -= (1.0 - foamMaps.Sample(tileSampler, (foamScroll[0].xy * gameTime.w + position) * foamScroll[0].w).x) * share.x;
	cover -= (1.0 - foamMaps.Sample(tileSampler, (foamScroll[1].xy * gameTime.w + position) * foamScroll[1].w).y) * share.y;
	cover -= (1.0 - foamMaps.Sample(tileSampler, (foamScroll[2].xy * gameTime.w + position) * foamScroll[2].w).z) * share.z;
	cover -= (1.0 - foamMaps.Sample(tileSampler, (foamScroll[3].xy * gameTime.w + position) * foamScroll[3].w).w) * waterBody.w;
	cover = saturate(cover);
	return float2(cover, 0.25 + 0.75 * (1.0 - cover) * (1.0 - cover));
}

float4 main(float4 pixel : SV_POSITION0, float foam_amount : COLOR1, float2 uv : TEXCOORD0, float3 plane_normal : TEXCOORD1, float3 tangent : TEXCOORD2, float3 bitangent : TEXCOORD3,
	float3 offset : OFFPOSITION0) : SV_TARGET0
{
	const float2 position = offset.xy + eyeOffset.xy;
	const float distance = length(offset);
	const float3 view = offset / distance;
	const float2 slope = get_slope(longWaves, position, waveTiles.x, waveFrames.x, waveRanges.x) + get_slope(middleWaves, position, waveTiles.y, waveFrames.y, waveRanges.y)
		+ get_slope(shortWaves, position, waveTiles.z, waveFrames.z, waveRanges.z);
	const float3 normal = normalize(float3(-slope, 1.0));
	const float nv = saturate(dot(normal, -view));
	float3 mirrored = reflect(view, normal);
	mirrored.z = abs(mirrored.z);

	const float3 luminance = float3(0.2126, 0.7152, 0.0722);
	const float3 ambient = get_ambient(offset, normal);
	const float smooth = 1.0 - roughness.x;
	const float3 lobe = normalize(lerp(normal, mirrored, smooth * (sqrt(smooth) + roughness.x)));
	const float3 sky = probeCubes.SampleLevel(linearSampler, float4(lobe, 0.0), roughness.x * 6.19355 - 0.193548) * probeExposure;
	const float open = dot(ambient, luminance) * max(1.26816, highlights.w * nv);
	const float3 reflection = roughness.w * sky * open / max(open + dot(sky, luminance), 0.000001);

	const float nl = saturate(dot(normal, sunDirection));
	const float3 sun = nl > 0.0 ? sunColor * nl * get_sun_share(offset, pixel.xy) : 0.0;
	const float3 light = sun + ambient;
	const float3 up_light = get_ambient(offset, float3(0.0, 0.0, 1.0));

	float3 body = waterBody.xyz * up_light;
	float cover = 0.0;
	if (foamTint.w > 0.0 && foam_amount > 0.0)
	{
		const float2 foam = get_foam(foam_amount, position);
		const float4 milk = foamRamps.SampleLevel(clampSampler, float2(foam_amount, 0.75), 0.0);
		cover = foam.x;
		body = lerp(body, milk.xyz * foam.y * light * 0.556917, milk.w);
	}

	const float rough = smoothstep(roughDistance.x, roughDistance.y, distance);
	float3 color = lerp(body, reflection, get_fresnel(nv) * lerp(1.0, highlights.z, rough));
	if (nl > 0.0)
	{
		const float3 middle = normalize(sunDirection - view);
		const float nh = saturate(dot(normal, middle));
		const float shine = get_highlight(roughness.y, nh, nl, nv) * highlights.x + get_highlight(roughness.z, nh, nl, nv) * highlights.y;
		color += shine * get_fresnel(nl) * pi * sun;
	}

	color = lerp(color, foamTint.xyz * light, cover);
	color = add_fog(color, offset, view, distance) * relHDRExposure.y;
	return float4(clamp(color, 0.0, 64512.0), 1.0);
}
)";
}
