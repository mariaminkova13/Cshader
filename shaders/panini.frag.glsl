#version 330 core
layout(location = 0) out vec4 FragColor;
layout(location = 1) out float FragDepth;
in vec2 TexCoords;
uniform sampler2D screen_tex;
uniform sampler2D depth_tex;

/* Projection model.
   0 = Rectilinear (preserves straight lines)
   1 = Panini (preserves vertical straight lines and lines through center)
   2 = Equirectangular (lat-long)
   3 = Fisheye Stereographic (preserves angles)
   4 = Fisheye Equisolid (preserves solid angle)
*/
uniform int projection_mode = 1;

/* Strength. Panini: D (0..1). Others: blend (0 = rectilinear, 1 = full). */
uniform float strength;

/* Fill (auto-zoom) to remove empty corners. 0 = none, 1 = minimal crop that keeps corners valid. */
uniform float fill;

/* Panini vertical compensation for very wide angles, -1 to 1. */
uniform float panini_s = 0.0;

/* Anisotropic filter radius caps (quality vs cost). */
uniform int max_major_radius = 5;
uniform int max_minor_radius = 3; //TODO what does this even doooo

/* Interpret fov_deg as vertical FOV (matches glm::perspective's fovy). */
uniform bool fov_is_vertical = true;

/* Camera FOV in degrees used to reconstruct the source perspective. */
uniform float fov_deg;

const float EPS = 1e-8;
const float OOB_SENTINEL = 1e9;

const vec2 CORNERS[4] = vec2[4](
	vec2(-1.0, -1.0),
	vec2( 1.0, -1.0),
	vec2(-1.0,  1.0),
	vec2( 1.0,  1.0)
);

bool in_01(vec2 uv) {
	return all(greaterThanEqual(uv, vec2(0.0))) && all(lessThanEqual(uv, vec2(1.0)));
}

vec3 ray_rectilinear(vec2 projected_xy) {
	return normalize(vec3(projected_xy, 1.0));
}

vec2 panini_forward(vec2 latlon, float d) {
	float denom = d + cos(latlon.y);
	float k = (d + 1.0) / denom;
	return vec2(k * sin(latlon.y), k * tan(latlon.x));
}

vec3 panini_inverse_s(vec2 projected_xy, float d, float s) {
	float dp1 = d + 1.0;
	float k = (projected_xy.x * projected_xy.x) / (dp1 * dp1);

	float disc = k * k * d * d - (k + 1.0) * (k * d * d - 1.0);
	if (disc <= 0.0) return ray_rectilinear(projected_xy);

	float c_lon = (-k * d + sqrt(disc)) / (k + 1.0);
	float S = dp1 / (d + c_lon);

	vec2 ang = vec2(atan(projected_xy.y, S), atan(projected_xy.x, S * c_lon)); // (lat, lon)

	float cos_lat = cos(ang.x);
	vec3 ray = vec3(cos_lat * sin(ang.y), sin(ang.x), cos_lat * cos(ang.y));

	if (ray.z > 0.0) {
		float q = ray.x / ray.z;
		q = (q * q) / ((d + 1.0) * (d + 1.0));
		ray.y *= mix(1.0, 1.0 / sqrt(1.0 + q), s);
	}
	return ray;
}

vec3 ray_from_lat_lon(vec2 latlon) {
	float cos_lat = cos(latlon.x);
	return vec3(cos_lat * sin(latlon.y), sin(latlon.x), cos_lat * cos(latlon.y));
}

vec3 ray_equirectangular(vec2 screen_xy, vec2 max_rect_xy) {
	vec2 max_latlon = atan(max_rect_xy.yx);
	return ray_from_lat_lon(screen_xy.yx * max_latlon);
}

vec3 ray_fisheye(vec2 screen_xy, vec2 max_rect_xy, float aspect, bool stereographic) {
	vec2 p = vec2(screen_xy.x * aspect, screen_xy.y);
	float r = length(p);
	if (r < EPS) return vec3(0.0, 0.0, 1.0);

	float theta_max = min(atan(max_rect_xy.x), atan(max_rect_xy.y));
	float theta = stereographic
		? 2.0 * atan(r * tan(0.5 * theta_max))
		: 2.0 * asin(clamp(r * sin(0.5 * theta_max), 0.0, 1.0));

	return normalize(vec3((p / r) * sin(theta), cos(theta)));
}

vec3 uv_blend_ray(vec3 rect_ray, vec3 proj_ray, float b) {
	vec2 uv_r = rect_ray.xy / max(rect_ray.z, EPS);
	vec2 uv_p = proj_ray.xy / max(proj_ray.z, EPS);
	return vec3(mix(uv_r, uv_p, b), 1.0);
}

vec3 projected_ray_for_mode(
	int mode,
	vec2 screen_xy,
	vec2 projected_xy,
	vec2 max_rect_xy,
	float aspect,
	float d,
	float panini_s_param
) {
	if (mode == 1) return panini_inverse_s(projected_xy, d, panini_s_param);
	if (mode == 2) return ray_equirectangular(screen_xy, max_rect_xy);
	if (mode == 3) return ray_fisheye(screen_xy, max_rect_xy, aspect, true);
	if (mode == 4) return ray_fisheye(screen_xy, max_rect_xy, aspect, false);
	return ray_rectilinear(projected_xy);
}

vec3 final_view_ray_for_screen_pos(
	vec2 screen_xy,
	int mode,
	vec2 max_rect_xy,
	float blend_strength,
	float d,
	float panini_s_param,
	float aspect
) {
	vec2 projected_xy = screen_xy * max_rect_xy;
	vec3 rect = ray_rectilinear(projected_xy);
	vec3 proj = projected_ray_for_mode(mode, screen_xy, projected_xy, max_rect_xy, aspect, d, panini_s_param);

	// Equirectangular blends in UV space because it looks better
	if (mode == 2) return uv_blend_ray(rect, proj, blend_strength);
	if (mode == 1) return proj;

	return mix(rect, proj, blend_strength);
}

vec4 sample_anisotropic(
	sampler2D tex,
	vec2 source_uv,
	vec2 texel_uv,
	vec2 dsource_dx_uv,
	vec2 dsource_dy_uv
) {
	#define IN01(U) (all(greaterThanEqual((U), vec2(0.0))) && all(lessThanEqual((U), vec2(1.0))))
	#define ACCUM(NEED_CHECK, UV, W) \
		if (!(NEED_CHECK) || IN01(UV)) { \
			sum  += textureGrad(tex, (UV), dsource_dx_uv, dsource_dy_uv) * (W); \
			wsum += (W); \
		}

	vec2 inv_texel_uv = 1.0 / max(texel_uv, vec2(EPS));
	vec2 fp_dx_tex = dsource_dx_uv * inv_texel_uv;
	vec2 fp_dy_tex = dsource_dy_uv * inv_texel_uv;

	vec2 fp_len = vec2(length(fp_dx_tex), length(fp_dy_tex));
	float major_len = max(fp_len.x, fp_len.y);
	float minor_len = min(fp_len.x, fp_len.y);

	if (major_len <= 1.0)
		return textureGrad(tex, clamp(source_uv, vec2(0.0), vec2(1.0)), dsource_dx_uv, dsource_dy_uv);

	bool dx_major = (fp_len.x >= fp_len.y);
	vec2 major_axis_tex = dx_major ? fp_dx_tex : fp_dy_tex;
	vec2 minor_axis_tex = dx_major ? fp_dy_tex : fp_dx_tex;

	vec2 major_step_uv = normalize(major_axis_tex) * texel_uv;
	vec2 minor_step_uv = normalize(minor_axis_tex) * texel_uv;

	vec2 len_pm = vec2(major_len, minor_len);
	ivec2 r = ivec2(
		clamp(int(ceil(len_pm.x - 1.0)), 1, clamp(max_major_radius, 1, 9)),
		clamp(int(ceil(len_pm.y - 1.0)), 0, clamp(max_minor_radius, 0, 6))
	);
	int major_radius = r.x;
	int minor_radius = r.y;

	vec2 sigma = max((len_pm - 1.0) * 0.85, vec2(0.35));
	float inv_2sig2_major = 0.5 / max(sigma.x * sigma.x, EPS);
	float inv_sig_minor   = 1.0 / max(sigma.y, EPS);

	vec2 kernel_extent = abs(major_step_uv) * float(major_radius) + abs(minor_step_uv) * float(minor_radius);
	bool need_check = !(all(greaterThanEqual(source_uv - kernel_extent, vec2(0.0)))
	                 && all(lessThanEqual(source_uv + kernel_extent, vec2(1.0))));

	vec4 minor_sum = vec4(0.0);
	float minor_wsum = 0.0;

	for (int mj = -6; mj <= 6; mj++) {
		if (abs(mj) > minor_radius) continue;

		float a = float(mj) * inv_sig_minor;
		float wj = exp(-0.5 * a * a);
		vec2 base_uv = source_uv + minor_step_uv * float(mj);

		vec4 sum = vec4(0.0);
		float wsum = 0.0;

		ACCUM(need_check, base_uv, 1.0)

		for (int mi = 1; mi <= 9; mi += 2) {
			if (mi > major_radius) break;

			int mi1 = mi + 1;
			float w0 = exp(-float(mi * mi) * inv_2sig2_major);

			if (mi1 <= major_radius) {
				float w1 = exp(-float(mi1 * mi1) * inv_2sig2_major);
				float W = w0 + w1;
				float pair = (float(mi) * w0 + float(mi1) * w1) / W;

				vec2 o = major_step_uv * pair;
				ACCUM(need_check, base_uv + o, W)
				ACCUM(need_check, base_uv - o, W)
			} else {
				vec2 o = major_step_uv * float(mi);
				ACCUM(need_check, base_uv + o, w0)
				ACCUM(need_check, base_uv - o, w0)
			}
		}

		if (wsum <= EPS) {
			sum  = textureGrad(tex, clamp(base_uv, vec2(0.0), vec2(1.0)), dsource_dx_uv, dsource_dy_uv);
			wsum = 1.0;
		}

		minor_sum  += (sum / wsum) * wj;
		minor_wsum += wj;
	}

	#undef ACCUM
	#undef IN01

	return minor_sum / minor_wsum;
}

float corner_oob_ratio_at_zoom(
	int mode,
	vec2 max_rect_xy,
	float blend_strength,
	float d,
	float panini_s_param,
	float aspect,
	float zoom
) {
	float worst = 1.0;
	float invz = 1.0 / max(zoom, EPS);

	for (int i = 0; i < 4; i++) {
		vec3 ray = final_view_ray_for_screen_pos(
			CORNERS[i] * invz, mode, max_rect_xy, blend_strength, d, panini_s_param, aspect
		);

		float ratio = OOB_SENTINEL;
		if (ray.z > 0.0) {
			vec2 r = abs(ray.xy / ray.z) / max_rect_xy;
			ratio = max(r.x, r.y);
		}
		worst = max(worst, ratio);
	}
	return worst;
}

float find_corner_fit_zoom_non_panini(
	int mode,
	vec2 max_rect_xy,
	float blend_strength,
	float d,
	float panini_s_param,
	float aspect
) {
	if (corner_oob_ratio_at_zoom(mode, max_rect_xy, blend_strength, d, panini_s_param, aspect, 1.0) <= 1.0)
		return 1.0;

	float lo = 1.0;
	float hi = 1.0;

	for (int i = 0; i < 6; i++) {
		hi *= 2.0;
		if (corner_oob_ratio_at_zoom(mode, max_rect_xy, blend_strength, d, panini_s_param, aspect, hi) <= 1.0)
			break;
	}

	for (int i = 0; i < 8; i++) {
		float mid = 0.5 * (lo + hi);
		if (corner_oob_ratio_at_zoom(mode, max_rect_xy, blend_strength, d, panini_s_param, aspect, mid) > 1.0)
			lo = mid;
		else
			hi = mid;
	}

	return hi;
}

void main() {

	vec2 tex_size = vec2(textureSize(screen_tex, 0));
	float aspect = tex_size.x / max(tex_size.y, 1.0);

	float half_tan = tan(0.5 * radians(clamp(fov_deg, 1.0, 179.0)));
	vec2 max_rect_xy = vec2(half_tan) * (fov_is_vertical ? vec2(aspect, 1.0) : vec2(1.0, 1.0 / aspect));

	// auto-zoom (fill) so panini/fisheye distortion doesn't leave empty corners
	float zoom = 1.0;
	if (fill > 0.0) {
		if (projection_mode == 1) {
			float d = strength;
			if (d > 0.0) {
				float lon_max = atan(max_rect_xy.x);
				float x_edge_p = abs(panini_forward(vec2(0.0, lon_max), d).x);
				if (x_edge_p > 0.0) {
					float fit_x = x_edge_p / max_rect_xy.x;
					zoom = mix(1.0, 1.0 / fit_x, fill);
				}
			}
		} else {
			float corner_zoom = find_corner_fit_zoom_non_panini(
				projection_mode, max_rect_xy, strength, strength, panini_s, aspect
			);
			zoom = mix(1.0, corner_zoom, fill);
		}
	}

	vec2 texel_uv = 1.0 / max(tex_size, vec2(1.0));
	vec2 screen_xy = (TexCoords * 2.0 - 1.0) / max(zoom, EPS);

	vec3 ray = final_view_ray_for_screen_pos(
		screen_xy, projection_mode, max_rect_xy, strength, strength, panini_s, aspect
	);

	vec4 out_color = vec4(0.0, 0.0, 0.0, 1.0);
	float out_depth = 1.0; // 1.0 = far plane / background, matches the "no geometry here" sentinel used elsewhere
	if (ray.z > 0.0) {
		vec2 source_uv = (ray.xy / ray.z) / max_rect_xy * 0.5 + 0.5;
		if (in_01(source_uv)) {
			vec2 duvdx = dFdx(source_uv);
			vec2 duvdy = dFdy(source_uv);
			out_color = sample_anisotropic(screen_tex, source_uv, texel_uv, duvdx, duvdy);
			// depth is sampled with a single tap (not the anisotropic color kernel) - blending
			// depth across a silhouette edge would produce a bogus in-between distance
			out_depth = texture(depth_tex, source_uv).r;
		}
	}

	FragColor = out_color;
	FragDepth = out_depth;
}
