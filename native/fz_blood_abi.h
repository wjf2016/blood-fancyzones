#ifndef FZ_BLOOD_ABI_H
#define FZ_BLOOD_ABI_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// 由 src/exports.blood 导出的核心算法函数（Blood `[T]` 在 C ABI 中为 `(ptr, len)`）
int32_t fz_blood_calc_template_zones(
    int32_t kind, int32_t zone_count, int32_t show_spacing, int32_t spacing, int32_t sens,
    int32_t wl, int32_t wt, int32_t wr, int32_t wb,
    int32_t* out_rects, size_t out_rects_len);

int32_t fz_blood_build_template_grid(
    int32_t kind, int32_t zone_count, int32_t show_spacing, int32_t spacing, int32_t sens,
    int32_t* out_dims, size_t out_dims_len,
    int32_t* out_rp, size_t out_rp_len,
    int32_t* out_cp, size_t out_cp_len,
    int32_t* out_map, size_t out_map_len);

int32_t fz_blood_calc_grid_zones(
    int32_t rows, int32_t cols,
    const int32_t* rows_pct, size_t rows_pct_len,
    const int32_t* cols_pct, size_t cols_pct_len,
    const int32_t* cell_map, size_t cell_map_len,
    int32_t show_spacing, int32_t spacing, int32_t sens,
    int32_t wl, int32_t wt, int32_t wr, int32_t wb,
    int32_t* out_rects, size_t out_rects_len);

int32_t fz_blood_calc_canvas_zones(
    int32_t ref_w, int32_t ref_h,
    const int32_t* src_xywh, size_t src_xywh_len,
    int32_t zone_count,
    int32_t wl, int32_t wt, int32_t wr, int32_t wb,
    int32_t* out_rects, size_t out_rects_len);

int32_t fz_blood_grid_split(
    int32_t rows, int32_t cols,
    const int32_t* rows_pct, size_t rows_pct_len,
    const int32_t* cols_pct, size_t cols_pct_len,
    const int32_t* cell_map, size_t cell_map_len,
    int32_t zone_id, int32_t vertical, int32_t ratio_pct,
    int32_t* out_dims, size_t out_dims_len,
    int32_t* out_rp, size_t out_rp_len,
    int32_t* out_cp, size_t out_cp_len,
    int32_t* out_map, size_t out_map_len);

int32_t fz_blood_grid_merge(
    int32_t rows, int32_t cols,
    const int32_t* rows_pct, size_t rows_pct_len,
    const int32_t* cols_pct, size_t cols_pct_len,
    const int32_t* cell_map, size_t cell_map_len,
    const int32_t* ids_in, size_t ids_len, int32_t id_count,
    int32_t* out_dims, size_t out_dims_len,
    int32_t* out_rp, size_t out_rp_len,
    int32_t* out_cp, size_t out_cp_len,
    int32_t* out_map, size_t out_map_len);

int32_t fz_blood_grid_delete(
    int32_t rows, int32_t cols,
    const int32_t* rows_pct, size_t rows_pct_len,
    const int32_t* cols_pct, size_t cols_pct_len,
    const int32_t* cell_map, size_t cell_map_len,
    int32_t zone_id,
    int32_t* out_dims, size_t out_dims_len,
    int32_t* out_rp, size_t out_rp_len,
    int32_t* out_cp, size_t out_cp_len,
    int32_t* out_map, size_t out_map_len);

int32_t fz_blood_grid_resize(
    int32_t rows, int32_t cols,
    const int32_t* rows_pct, size_t rows_pct_len,
    const int32_t* cols_pct, size_t cols_pct_len,
    const int32_t* cell_map, size_t cell_map_len,
    int32_t is_vertical, int32_t splitter_idx, int32_t delta_pct,
    int32_t* out_dims, size_t out_dims_len,
    int32_t* out_rp, size_t out_rp_len,
    int32_t* out_cp, size_t out_cp_len,
    int32_t* out_map, size_t out_map_len);

int32_t fz_blood_hit_test(
    const int32_t* rects_in, size_t rects_len, int32_t zone_count,
    int32_t x, int32_t y, int32_t sensitivity, int32_t algo, int32_t cycle_idx);

int32_t fz_blood_union_zones(
    const int32_t* rects_in, size_t rects_len, int32_t zone_count,
    const int32_t* indices_in, size_t indices_len, int32_t idx_count,
    int32_t* out_rect, size_t out_rect_len);

int32_t fz_blood_zones_in_drag(
    const int32_t* rects_in, size_t rects_len, int32_t zone_count,
    int32_t ax, int32_t ay, int32_t cx, int32_t cy, int32_t sensitivity,
    int32_t* out_indices, size_t out_indices_len);

int32_t fz_blood_next_zone_dir(
    const int32_t* rects_in, size_t rects_len, int32_t zone_count,
    int32_t wl, int32_t wt, int32_t wr, int32_t wb, int32_t dir);

int32_t fz_blood_find_zone_for_window(
    const int32_t* rects_in, size_t rects_len, int32_t zone_count,
    int32_t wl, int32_t wt, int32_t wr, int32_t wb);

int32_t fz_blood_is_excluded(
    const uint8_t* excluded_utf8, size_t excluded_len,
    const uint8_t* proc_utf8, size_t proc_len);

int32_t fz_blood_json_unescape_str(
    const uint8_t* raw_utf8, size_t raw_len,
    uint8_t* out_utf8, size_t out_len);

#ifdef __cplusplus
}
#endif

#endif // FZ_BLOOD_ABI_H
