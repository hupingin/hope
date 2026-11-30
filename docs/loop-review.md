# Hope 引擎 —— 循环代码人工审查清单

> 自动提取全项目中所有 *循环语句*（`for` / `while` / `do...while`）的完整代码片段，供人工核对。
> 生成方式：字符级扫描（已剔除注释与字符串字面量），不含宏内循环、不含 `.h` 文件。

- **循环总数**：1430
- **类型分布**：for 996 / while 430 / do 4
- **自动标记**：无界循环 25 处、嵌套 ≥2 层 23 处、循环体 >30 行 29 处
- **生成时间**：2026-11-30

## 目录

1. [总览统计](#总览统计)
2. [重点核对项（自动标记）](#重点核对项自动标记)
3. [全量循环清单（按模块）](#全量循环清单按模块)

## 总览统计

| 模块 | 文件数 | 循环数 | 无界 | 嵌套≥2层 | 长体>30行 |
|---|---|---|---|---|---|
| 引擎核心 | 7 | 152 | 0 | 2 | 2 |
| base 基础设施 | 1 | 24 | 0 | 0 | 0 |
| platform 平台层 | 1 | 9 | 0 | 0 | 0 |
| render 光栅/位图/字体 | 5 | 173 | 8 | 5 | 4 |
| dom 文档树 | 1 | 18 | 0 | 0 | 0 |
| html 解析 | 2 | 32 | 0 | 0 | 2 |
| css 样式 | 2 | 226 | 1 | 2 | 4 |
| layout 布局 | 1 | 133 | 2 | 10 | 2 |
| paint 绘制 | 4 | 123 | 0 | 2 | 7 |
| canvas 画布 | 1 | 28 | 0 | 2 | 0 |
| js 引擎 | 19 | 512 | 14 | 0 | 8 |
| **合计** | 44 | **1430** | 25 | 23 | 29 |

## 重点核对项（自动标记）

### 2.1 无界循环（`for(;;)` / `while(1)`）

请确认每个都有可达的 `break`/`return` 出口。

| # | 位置 | 所属函数 | 体行数 | 出口 |
|---|---|---|---|---|
| 1 | `src/css/hpe_css.c` L6044 | `skip_ws_comments` | 12 | 有 break/return |
| 2 | `src/js/hpe_js_gc.c` L421 | `hpe_js_gc_collect` | 5 | 有 break/return |
| 3 | `src/js/hpe_js_interp.c` L4243 | `exec_for` | 15 | 有 break/return |
| 4 | `src/js/hpe_js_interp.c` L7144 | `replaceall_plain` | 21 | 有 break/return |
| 5 | `src/js/hpe_js_interp.c` L7282 | `string_matchAll` | 15 | 有 break/return |
| 6 | `src/js/hpe_js_interp.c` L9903 | `json_parse_array` | 12 | 有 break/return |
| 7 | `src/js/hpe_js_interp.c` L9936 | `json_parse_object` | 22 | 有 break/return |
| 8 | `src/js/hpe_js_interp.c` L10531 | `string_replace_regex` | 28 | 有 break/return |
| 9 | `src/js/hpe_js_interp.c` L10693 | `match_regex_global` | 17 | 有 break/return |
| 10 | `src/js/hpe_js_interp.c` L11915 | `string_split_regex` | 37 | 有 break/return |
| 11 | `src/js/hpe_js_interp.c` L11983 | `string_split_plain` | 14 | 有 break/return |
| 12 | `src/js/hpe_js_parser.c` L2631 | `p_member_tail` | 22 | 有 break/return |
| 13 | `src/js/hpe_js_parser.c` L3261 | `p_rel` | 18 | 有 break/return |
| 14 | `src/js/hpe_js_parser.c` L3538 | `p_var_decl` | 16 | 有 break/return |
| 15 | `src/js/hpe_js_value.c` L1344 | `parse_radix_prefix` | 10 | 有 break/return |
| 16 | `src/layout/hpe_layout.c` L2497 | `place_float` | 21 | 有 break/return |
| 17 | `src/layout/hpe_layout.c` L3673 | `grid_find_slot` | 23 | 有 break/return |
| 18 | `src/render/hpe_image.c` L799 | `gif_lzw_decode` | 30 | 有 break/return |
| 19 | `src/render/hpe_image.c` L984 | `gif_handle_extension` | 7 | 有 break/return |
| 20 | `src/render/hpe_image.c` L1007 | `gif_read_subblocks` | 21 | 有 break/return |
| 21 | `src/render/hpe_image.c` L1136 | `gif_scan_blocks` | 16 | 有 break/return |
| 22 | `src/render/hpe_image.c` L1435 | `inf_codes` | 15 | 有 break/return |
| 23 | `src/render/hpe_image.c` L2168 | `png_read_chunks` | 28 | 有 break/return |
| 24 | `src/render/hpe_image.c` L3101 | `jpeg_refine_walk` | 16 | 有 break/return |
| 25 | `src/render/hpe_image.c` L3551 | `jpeg_parse_segments` | 49 | 有 break/return |

### 2.2 嵌套 ≥2 层

| # | 位置 | 所属函数 | 嵌套深度 |
|---|---|---|---|
| 1 | `src/layout/hpe_layout.c` L4332 | `table_place_slots` | 3 |
| 2 | `src/canvas/hpe_canvas.c` L691 | `canvas_fill_subpath` | 2 |
| 3 | `src/canvas/hpe_canvas.c` L699 | `canvas_fill_subpath` | 2 |
| 4 | `src/css/hpe_css.c` L3285 | `grid_expand_repeat` | 2 |
| 5 | `src/css/hpe_css.c` L3288 | `grid_expand_repeat` | 2 |
| 6 | `src/hope.c` L1565 | `debug_dump_document` | 2 |
| 7 | `src/hope.c` L4129 | `print_text_by_id` | 2 |
| 8 | `src/layout/hpe_layout.c` L3871 | `grid_measure_rows` | 2 |
| 9 | `src/layout/hpe_layout.c` L4174 | `table_slots_for_row` | 2 |
| 10 | `src/layout/hpe_layout.c` L4329 | `table_place_slots` | 2 |
| 11 | `src/layout/hpe_layout.c` L4371 | `table_col_pref_widths` | 2 |
| 12 | `src/layout/hpe_layout.c` L4384 | `table_col_pref_widths` | 2 |
| 13 | `src/layout/hpe_layout.c` L4389 | `table_col_pref_widths` | 2 |
| 14 | `src/layout/hpe_layout.c` L4432 | `table_measure_rows` | 2 |
| 15 | `src/layout/hpe_layout.c` L4436 | `table_measure_rows` | 2 |
| 16 | `src/layout/hpe_layout.c` L4463 | `table_place_cells` | 2 |
| 17 | `src/paint/hpe_paint.c` L1834 | `paint_box_line_runs_vertical` | 2 |
| 18 | `src/paint/hpe_svg.c` L649 | `fill_polys` | 2 |
| 19 | `src/render/hpe_image.c` L2303 | `png_place_adam7` | 2 |
| 20 | `src/render/hpe_image.c` L2594 | `jpeg_idct` | 2 |
| 21 | `src/render/hpe_image.c` L2603 | `jpeg_idct` | 2 |
| 22 | `src/render/hpe_image.c` L3289 | `jpeg_scan_mcus` | 2 |
| 23 | `src/render/hpe_image.c` L3345 | `jpeg_idct_planes` | 2 |

### 2.3 循环体 >30 行

| # | 位置 | 所属函数 | 体行数 | 类型 |
|---|---|---|---|---|
| 1 | `src/render/hpe_image.c` L3551-3599 | `jpeg_parse_segments` | 49 | `for` |
| 2 | `src/html/hpe_html.c` L887-931 | `parse_attributes` | 45 | `while` |
| 3 | `src/paint/hpe_paint.c` L2016-2059 | `paint_box_inline_frags` | 44 | `for` |
| 4 | `src/css/hpe_css.c` L7285-7326 | `var_resolve` | 42 | `while` |
| 5 | `src/js/hpe_js_interp.c` L2801-2841 | `object_literal` | 41 | `for` |
| 6 | `src/html/hpe_encoding.c` L114-153 | `is_valid_utf8` | 40 | `while` |
| 7 | `src/paint/hpe_paint.c` L1393-1432 | `group_composite` | 40 | `for` |
| 8 | `src/render/hpe_font.c` L545-584 | `segments_build` | 40 | `while` |
| 9 | `src/layout/hpe_layout.c` L3955-3993 | `grid_place_items` | 39 | `for` |
| 10 | `src/paint/hpe_paint.c` L1901-1938 | `paint_box_line_runs` | 38 | `for` |
| 11 | `src/render/hpe_image.c` L485-522 | `bmp_decode_row` | 38 | `for` |
| 12 | `src/hope.c` L201-237 | `collect_styles` | 37 | `for` |
| 13 | `src/js/hpe_js_interp.c` L11915-11951 | `string_split_regex` | 37 | `for` |
| 14 | `src/paint/hpe_paint.c` L1395-1431 | `group_composite` | 37 | `for` |
| 15 | `src/hope_anim.c` L289-323 | `anim_start_transitions` | 35 | `for` |
| 16 | `src/js/hpe_js_parser.c` L2184-2218 | `p_object_props` | 35 | `while` |
| 17 | `src/paint/hpe_paint.c` L2025-2058 | `paint_box_inline_frags` | 34 | `for` |
| 18 | `src/js/hpe_js_interp.c` L1681-1713 | `pattern_each_object` | 33 | `for` |
| 19 | `src/js/hpe_js_interp.c` L9497-9529 | `json_quote` | 33 | `for` |
| 20 | `src/js/hpe_js_regex.c` L754-786 | `re_parse_seq` | 33 | `while` |
| 21 | `src/layout/hpe_layout.c` L1522-1554 | `para_place_text` | 33 | `while` |
| 22 | `src/css/hpe_css.c` L5685-5716 | `selector_matches` | 32 | `while` |
| 23 | `src/js/hpe_js_interp.c` L10412-10443 | `repl_expand` | 32 | `while` |
| 24 | `src/paint/hpe_svg.c` L2441-2472 | `points_bbox` | 32 | `while` |
| 25 | `src/css/hpe_css.c` L969-999 | `parse_transform` | 31 | `while` |
| 26 | `src/css/hpe_css.c` L5187-5217 | `parse_selector_list` | 31 | `while` |
| 27 | `src/js/hpe_js_parser.c` L876-906 | `lex_all` | 31 | `while` |
| 28 | `src/paint/hpe_paint.c` L419-449 | `paint_text_decorations` | 31 | `for` |
| 29 | `src/render/hpe_image.c` L3031-3061 | `jpeg_decode_block_ac_first` | 31 | `for` |

## 全量循环清单（按模块）

### 引擎核心（152 个）

#### `src/hope.c`（52 个）

- **L94–107** · `for` · 14 行 · 嵌套0 · 函数 `find_base_href`

  ```c
     94	    for (child = node->first_child; child; child = child->next_sibling) {
     95	        if (child->type == HPE_NODE_ELEMENT) {
     96	            const char *base = NULL;
     97	            if (strcmp(child->tag, "base") == 0)
     98	                base = hpe_dom_attr(child, "href");
     99	            if (base && *base)
    100	                return base;
    101	            {
    102	                const char *found = find_base_href(child);
    103	                if (found)
    104	                    return found;
    105	            }
    106	        }
    107	    }
  ```

- **L147–157** · `for` · 11 行 · 嵌套0 · 函数 `normalize_rel`

  ```c
    147	    for (; rel && *rel && o + 1 < out_size; rel++) {
    148	        if (hpe_is_space(*rel)) {
    149	            if (!last_space) {
    150	                out[o++] = ' ';
    151	                last_space = 1;
    152	            }
    153	        } else {
    154	            out[o++] = (char)hpe_ascii_lower((unsigned char)*rel);
    155	            last_space = 0;
    156	        }
    157	    }
  ```

- **L158–159** · `while` · 2 行 · 嵌套0 · 函数 `normalize_rel`

  ```c
    158	    while (o > 0 && out[o - 1] == ' ')
    159	        o--;
  ```

- **L177–184** · `while` · 8 行 · 嵌套0 · 函数 `rel_has_token`

  ```c
    177	    while (*p) {
    178	        while (*p == ' ')
    179	            p++;
    180	        if (hpe_str_ieq_n(p, token, tl) && (p[tl] == ' ' || p[tl] == '\0'))
    181	            return 1;
    182	        while (*p && *p != ' ')
    183	            p++;
    184	    }
  ```

- **L178–179** · `while` · 2 行 · 嵌套1 · 函数 `rel_has_token`

  ```c
    178	        while (*p == ' ')
    179	            p++;
  ```

- **L182–183** · `while` · 2 行 · 嵌套1 · 函数 `rel_has_token`

  ```c
    182	        while (*p && *p != ' ')
    183	            p++;
  ```

- **L201–237** · `for` · 37 行 · 嵌套0 · 函数 `collect_styles` ⚠ 长体37行

  ```c
    201	    for (child = node->first_child; child; child = child->next_sibling) {
    202	        if (child->type != HPE_NODE_ELEMENT)
    203	            continue;
    204	
    205	        if (strcmp(child->tag, "style") == 0) {
    206	            HpeDomNode *text = child->first_child;
    207	            if (text && text->type == HPE_NODE_TEXT && text->text)
    208	                hpe_css_parse(&engine->sheet, text->text, strlen(text->text));
    209	        } else if (strcmp(child->tag, "link") == 0) {
    210	            const char *rel = hpe_dom_attr(child, "rel");
    211	            const char *href = hpe_dom_attr(child, "href");
    212	            if (rel && href) {
    213	                if (rel_has_token(rel, "stylesheet")) {
    214	                    char full[HPE_MAX_PATH] = {0};
    215	                    char *css = NULL;
    216	                    resolve_url(engine, full, sizeof(full), dir, href);
    217	                    css = hpe_read_file(full, NULL);
    218	                    if (css) {
    219	                        hpe_css_parse(&engine->sheet, css, strlen(css));
    220	                        hpe_free(css);
    221	                    } else {
    222	                        fprintf(stderr, "hope: cannot open stylesheet %s\n", full);
    223	                    }
    224	                } else if (engine->link_count < HPE_MAX_LINKS) {
    225	                    /* record non-stylesheet resource hints (icon/preload/...) */
    226	                    int idx = engine->link_count++;
    227	                    char tokens[24] = {0};
    228	                    normalize_rel(rel, tokens, sizeof(tokens));
    229	                    snprintf(engine->links[idx].rel, sizeof(engine->links[idx].rel), "%s",
    230	                             tokens);
    231	                    resolve_url(engine, engine->links[idx].href,
    232	                                sizeof(engine->links[idx].href), dir, href);
    233	                }
    234	            }
    235	        }
    236	        collect_styles(engine, child, dir);
    237	    }
  ```

- **L411–413** · `for` · 3 行 · 嵌套0 · 函数 `dom_is_ancestor`

  ```c
    411	    for (; node; node = node->parent)
    412	        if (node == anc)
    413	            return 1;
  ```

- **L433–434** · `while` · 2 行 · 嵌套0 · 函数 `note_reflow_node`

  ```c
    433	    while (node && node->type != HPE_NODE_ELEMENT)
    434	        node = node->parent;
  ```

- **L561–562** · `for` · 2 行 · 嵌套0 · 函数 `restyle_boxes`

  ```c
    561	    for (child = box->first_child; child; child = child->next)
    562	        restyle_boxes(child, sheet, &child_parent);
  ```

- **L691–694** · `for` · 4 行 · 嵌套0 · 函数 `path_basename`

  ```c
    691	    for (p = path; *p; p++) {
    692	        if (*p == '/' || *p == '\\')
    693	            base = p + 1;
    694	    }
  ```

- **L750–751** · `for` · 2 行 · 嵌套0 · 函数 `dump_boxes`

  ```c
    750	    for (i = 0; i < depth; i++)
    751	        fprintf(stderr, "  ");
  ```

- **L758–760** · `for` · 3 行 · 嵌套0 · 函数 `dump_boxes`

  ```c
    758	    for (i = 0; i < box->line_count; i++)
    759	        fprintf(stderr, "        line y=%.0f h=%.0f w=%.0f runs=%d\n", box->lines[i].y,
    760	                box->lines[i].height, box->lines[i].width, box->lines[i].run_count);
  ```

- **L761–772** · `for` · 12 行 · 嵌套0 · 函数 `dump_boxes`

  ```c
    761	    for (i = 0; i < box->line_count; i++) {
    762	        int ri = 0;
    763	        for (ri = 0; ri < box->lines[i].run_count; ri++) {
    764	            HpeTextRun *run = &box->lines[i].runs[ri];
    765	            if (run->atomic)
    766	                fprintf(stderr, "          run x=%.1f w=%.1f <atomic>\n", run->x, run->width);
    767	            else if (run->font)
    768	                fprintf(stderr, "          run x=%.1f w=%.1f \"%.*s\" #%02x%02x%02x\n", run->x,
    769	                        run->width, run->len > 24 ? 24 : run->len, run->text, run->color.r,
    770	                        run->color.g, run->color.b);
    771	        }
    772	    }
  ```

- **L763–771** · `for` · 9 行 · 嵌套1 · 函数 `dump_boxes`

  ```c
    763	        for (ri = 0; ri < box->lines[i].run_count; ri++) {
    764	            HpeTextRun *run = &box->lines[i].runs[ri];
    765	            if (run->atomic)
    766	                fprintf(stderr, "          run x=%.1f w=%.1f <atomic>\n", run->x, run->width);
    767	            else if (run->font)
    768	                fprintf(stderr, "          run x=%.1f w=%.1f \"%.*s\" #%02x%02x%02x\n", run->x,
    769	                        run->width, run->len > 24 ? 24 : run->len, run->text, run->color.r,
    770	                        run->color.g, run->color.b);
    771	        }
  ```

- **L773–774** · `for` · 2 行 · 嵌套0 · 函数 `dump_boxes`

  ```c
    773	    for (child = box->first_child; child; child = child->next)
    774	        dump_boxes(child, depth + 1);
  ```

- **L793–799** · `for` · 7 行 · 嵌套0 · 函数 `collect_script_nodes`

  ```c
    793	    for (child = node->first_child; child; child = child->next_sibling) {
    794	        if (child->type != HPE_NODE_ELEMENT)
    795	            continue;
    796	        if (strcmp(child->tag, "script") == 0 && *count < max)
    797	            out[(*count)++] = child;
    798	        collect_script_nodes(child, out, max, count);
    799	    }
  ```

- **L941–944** · `while` · 4 行 · 嵌套0 · 函数 `hope_write_hook`

  ```c
    941	    while ((child = src->first_child) != NULL) {
    942	        hpe_dom_detach(child);
    943	        hpe_dom_append(frag, child);
    944	    }
  ```

- **L1066–1069** · `for` · 4 行 · 嵌套0 · 函数 `run_scripts`

  ```c
   1066	    for (i = 0; i < count; i++) {
   1067	        g_cur_script = scripts[i];
   1068	        run_one_script(engine, scripts[i], dir);
   1069	    }
  ```

- **L1091–1102** · `for` · 12 行 · 嵌套0 · 函数 `dump_dom`

  ```c
   1091	    for (child = node->first_child; child; child = child->next_sibling) {
   1092	        for (i = 0; i < depth; i++)
   1093	            fprintf(stderr, "  ");
   1094	        if (child->type == HPE_NODE_ELEMENT) {
   1095	            const char *cls = hpe_dom_attr(child, "class");
   1096	            fprintf(stderr, "<%s%s%s>\n", child->tag, cls ? " class=" : "", cls ? cls : "");
   1097	            dump_dom(child, depth + 1);
   1098	        } else if (child->type == HPE_NODE_TEXT) {
   1099	            int len = child->text ? (int)strlen(child->text) : 0;
   1100	            fprintf(stderr, "\"%.40s\" (%d bytes)\n", child->text ? child->text : "", len);
   1101	        }
   1102	    }
  ```

- **L1092–1093** · `for` · 2 行 · 嵌套1 · 函数 `dump_dom`

  ```c
   1092	        for (i = 0; i < depth; i++)
   1093	            fprintf(stderr, "  ");
  ```

- **L1310–1320** · `while` · 11 行 · 嵌套0 · 函数 `hope_box_for_node`

  ```c
   1310	    while (root) {
   1311	        HpeBox *hit = NULL;
   1312	        if (root->node == node)
   1313	            return root;
   1314	        if (root->first_child) {
   1315	            hit = hope_box_for_node(root->first_child, node);
   1316	            if (hit)
   1317	                return hit;
   1318	        }
   1319	        root = root->next;
   1320	    }
  ```

- **L1556–1577** · `for` · 22 行 · 嵌套0 · 函数 `debug_dump_document`

  ```c
   1556	    for (ri = 0; ri < engine->sheet.rule_count && ri < 40; ri++) {
   1557	        HpeRule *r = &engine->sheet.rules[ri];
   1558	        int si = 0, di = 0;
   1559	        fprintf(stderr, "  rule %d: %d selectors, %d decls, spec=%d\n", ri, r->selector_count,
   1560	                r->decl_count, r->selector_count ? r->selectors[0].specificity : -1);
   1561	        for (si = 0; si < r->selector_count; si++) {
   1562	            HpeSelector *s = &r->selectors[si];
   1563	            int pi = 0;
   1564	            fprintf(stderr, "    sel:");
   1565	            for (pi = 0; pi < s->count; pi++) {
   1566	                HpeCompound *c = &s->parts[pi];
   1567	                fprintf(stderr, " [%s%s%s cls=%d]", c->tag ? c->tag : "*", c->id ? "#" : "",
   1568	                        c->id ? c->id : "", c->class_count);
   1569	                if (c->class_count)
   1570	                    fprintf(stderr, "(.%s)", c->classes[0]);
   1571	            }
   1572	            fprintf(stderr, "\n");
   1573	        }
   1574	        for (di = 0; di < r->decl_count; di++)
   1575	            fprintf(stderr, "    decl set=0x%llx font=%.1f\n",
   1576	                    (unsigned long long)r->decls[di].set, r->decls[di].font_size);
   1577	    }
  ```

- **L1561–1573** · `for` · 13 行 · 嵌套1 · 函数 `debug_dump_document`

  ```c
   1561	        for (si = 0; si < r->selector_count; si++) {
   1562	            HpeSelector *s = &r->selectors[si];
   1563	            int pi = 0;
   1564	            fprintf(stderr, "    sel:");
   1565	            for (pi = 0; pi < s->count; pi++) {
   1566	                HpeCompound *c = &s->parts[pi];
   1567	                fprintf(stderr, " [%s%s%s cls=%d]", c->tag ? c->tag : "*", c->id ? "#" : "",
   1568	                        c->id ? c->id : "", c->class_count);
   1569	                if (c->class_count)
   1570	                    fprintf(stderr, "(.%s)", c->classes[0]);
   1571	            }
   1572	            fprintf(stderr, "\n");
   1573	        }
  ```

- **L1565–1571** · `for` · 7 行 · 嵌套2 · 函数 `debug_dump_document` ⚠ 嵌套2层

  ```c
   1565	            for (pi = 0; pi < s->count; pi++) {
   1566	                HpeCompound *c = &s->parts[pi];
   1567	                fprintf(stderr, " [%s%s%s cls=%d]", c->tag ? c->tag : "*", c->id ? "#" : "",
   1568	                        c->id ? c->id : "", c->class_count);
   1569	                if (c->class_count)
   1570	                    fprintf(stderr, "(.%s)", c->classes[0]);
   1571	            }
  ```

- **L1574–1576** · `for` · 3 行 · 嵌套1 · 函数 `debug_dump_document`

  ```c
   1574	        for (di = 0; di < r->decl_count; di++)
   1575	            fprintf(stderr, "    decl set=0x%llx font=%.1f\n",
   1576	                    (unsigned long long)r->decls[di].set, r->decls[di].font_size);
  ```

- **L1711–1712** · `for` · 2 行 · 嵌套0 · 函数 `run_test_hooks`

  ```c
   1711	        for (tok = strtok(ids, ";"); tok; tok = strtok(NULL, ";"))
   1712	            click_element_by_id(engine, tok);
  ```

- **L1729–1730** · `for` · 2 行 · 嵌套0 · 函数 `run_test_hooks`

  ```c
   1729	        for (i = 0; i < n; i++)
   1730	            hpe_engine_tick(engine);
  ```

- **L1735–1736** · `while` · 2 行 · 嵌套0 · 函数 `run_test_hooks`

  ```c
   1735	        while (hpe_time_seconds() - t0 < wait)
   1736	            hpe_engine_tick(engine);
  ```

- **L1891–1892** · `for` · 2 行 · 嵌套0 · 函数 `nav_push`

  ```c
   1891	        for (i = 1; i < HPE_NAV_MAX; i++)
   1892	            memcpy(engine->nav[i - 1], engine->nav[i], HPE_MAX_PATH);
  ```

- **L2096–2097** · `for` · 2 行 · 嵌套0 · 函数 `hpe_engine_tab_close`

  ```c
   2096	    for (i = index; i < engine->tab_count - 1; i++)
   2097	        engine->tabs[i] = engine->tabs[i + 1];
  ```

- **L2236–2238** · `for` · 3 行 · 嵌套0 · 函数 `find_scroll_container`

  ```c
   2236	    for (child = box->first_child; child; child = child->next)
   2237	        best = find_scroll_container(child, x, y_vp, page_scroll, elem_scroll + box->scroll_y,
   2238	                                     best);
  ```

- **L2511–2517** · `for` · 7 行 · 嵌套0 · 函数 `drop_suffix_is`

  ```c
   2511	    for (i = 0; i < m; i++) {
   2512	        char a = path[n - m + i];
   2513	        if (a >= 'A' && a <= 'Z')
   2514	            a = (char)(a - 'A' + 'a');
   2515	        if (a != suffix[i])
   2516	            return 0;
   2517	    }
  ```

- **L2568–2569** · `for` · 2 行 · 嵌套0 · 函数 `hpe_engine_drop_files`

  ```c
   2568	        for (i = 0; i < count; i++)
   2569	            hpe_js_dom_drag_data_add_file(engine->js, paths[i]);
  ```

- **L2627–2633** · `for` · 7 行 · 嵌套0 · 函数 `key_names_of`

  ```c
   2627	    for (i = 0; table[i].key; i++) {
   2628	        if (table[i].vk == vk) {
   2629	            snprintf(key, n, "%s", table[i].key);
   2630	            snprintf(code, n, "%s", table[i].code);
   2631	            return;
   2632	        }
   2633	    }
  ```

- **L2662–2663** · `while` · 2 行 · 嵌套0 · 函数 `hpe_engine_key_event`

  ```c
   2662	        while (node && node->type != HPE_NODE_ELEMENT)
   2663	            node = node->first_child;
  ```

- **L2748–2751** · `for` · 4 行 · 嵌套0 · 函数 `tree_has_sticky`

  ```c
   2748	    for (child = box->first_child; child; child = child->next) {
   2749	        if (child->style.position == HPE_POS_STICKY || tree_has_sticky(child))
   2750	            return 1;
   2751	    }
  ```

- **L2777–2785** · `for` · 9 行 · 嵌套0 · 函数 `collect_fixed_boxes`

  ```c
   2777	    for (child = box->first_child; child; child = child->next) {
   2778	        if (child->style.position == HPE_POS_FIXED && *count < max) {
   2779	            out[*count].box = child;
   2780	            out[*count].clip = child->border_box;
   2781	            out[*count].clip.y += origin_y;
   2782	            (*count)++;
   2783	        }
   2784	        collect_fixed_boxes(child, out, max, count, origin_y);
   2785	    }
  ```

- **L2996–2998** · `for` · 3 行 · 嵌套0 · 函数 `render_scrolled`

  ```c
   2996	    for (i = 0; i < fc; i++)
   2997	        hpe_paint_region(&engine->pm, engine->root, engine->painted_scroll, bg, fixed[i].clip,
   2998	                         (float)origin_y);
  ```

- **L3354–3358** · `for` · 5 行 · 嵌套0 · 函数 `hit_test_box`

  ```c
   3354	    for (child = box->first_child; child; child = child->next) {
   3355	        HpeBox *r = hit_test_box(child, x, y_vp, scroll);
   3356	        if (r)
   3357	            return r; /* deepest match wins */
   3358	    }
  ```

- **L3392–3393** · `while` · 2 行 · 嵌套0 · 函数 `node_from_hit`

  ```c
   3392	    while (node && node->type != HPE_NODE_ELEMENT)
   3393	        node = node->parent;
  ```

- **L3408–3412** · `for` · 5 行 · 嵌套0 · 函数 `clear_hover_flags`

  ```c
   3408	    for (; node; node = node->next_sibling) {
   3409	        node->hovered = 0;
   3410	        if (node->first_child)
   3411	            clear_hover_flags(node->first_child);
   3412	    }
  ```

- **L3426–3430** · `for` · 5 行 · 嵌套0 · 函数 `clear_target_flags`

  ```c
   3426	    for (; node; node = node->next_sibling) {
   3427	        node->targeted = 0;
   3428	        if (node->first_child)
   3429	            clear_target_flags(node->first_child);
   3430	    }
  ```

- **L3969–3985** · `while` · 17 行 · 嵌套0 · 函数 `click_element_by_id`

  ```c
   3969	    while (qh < qt) {
   3970	        HpeDomNode *cur = queue[qh++];
   3971	        HpeDomNode *c = NULL;
   3972	        for (c = cur->first_child; c; c = c->next_sibling) {
   3973	            if (c->type == HPE_NODE_ELEMENT) {
   3974	                const char *aid = hpe_dom_attr(c, "id");
   3975	                if (aid && strcmp(aid, id) == 0) {
   3976	                    found = c;
   3977	                    break;
   3978	                }
   3979	                if (qt < qcap)
   3980	                    queue[qt++] = c;
   3981	            }
   3982	        }
   3983	        if (found)
   3984	            break;
   3985	    }
  ```

- **L3972–3982** · `for` · 11 行 · 嵌套1 · 函数 `click_element_by_id`

  ```c
   3972	        for (c = cur->first_child; c; c = c->next_sibling) {
   3973	            if (c->type == HPE_NODE_ELEMENT) {
   3974	                const char *aid = hpe_dom_attr(c, "id");
   3975	                if (aid && strcmp(aid, id) == 0) {
   3976	                    found = c;
   3977	                    break;
   3978	                }
   3979	                if (qt < qcap)
   3980	                    queue[qt++] = c;
   3981	            }
   3982	        }
  ```

- **L4017–4033** · `while` · 17 行 · 嵌套0 · 函数 `find_element_by_id`

  ```c
   4017	    while (qh < qt) {
   4018	        HpeDomNode *cur = queue[qh++];
   4019	        HpeDomNode *c = NULL;
   4020	        for (c = cur->first_child; c; c = c->next_sibling) {
   4021	            if (c->type == HPE_NODE_ELEMENT) {
   4022	                const char *aid = hpe_dom_attr(c, "id");
   4023	                if (aid && strcmp(aid, id) == 0) {
   4024	                    found = c;
   4025	                    break;
   4026	                }
   4027	                if (qt < qcap)
   4028	                    queue[qt++] = c;
   4029	            }
   4030	        }
   4031	        if (found)
   4032	            break;
   4033	    }
  ```

- **L4020–4030** · `for` · 11 行 · 嵌套1 · 函数 `find_element_by_id`

  ```c
   4020	        for (c = cur->first_child; c; c = c->next_sibling) {
   4021	            if (c->type == HPE_NODE_ELEMENT) {
   4022	                const char *aid = hpe_dom_attr(c, "id");
   4023	                if (aid && strcmp(aid, id) == 0) {
   4024	                    found = c;
   4025	                    break;
   4026	                }
   4027	                if (qt < qcap)
   4028	                    queue[qt++] = c;
   4029	            }
   4030	        }
  ```

- **L4063–4070** · `for` · 8 行 · 嵌套0 · 函数 `type_into_by_id`

  ```c
   4063	    for (p = text + 1; *p;) {
   4064	        uint32_t cp = 0;
   4065	        int n = hpe_utf8_next(p, &cp);
   4066	        if (n <= 0)
   4067	            break;
   4068	        hpe_engine_key_event(engine, 0, (int)cp, 0, 0, 0);
   4069	        p += n;
   4070	    }
  ```

- **L4114–4140** · `while` · 27 行 · 嵌套0 · 函数 `print_text_by_id`

  ```c
   4114	    while (sp > 0) {
   4115	        HpeDomNode *cur = stack[--sp];
   4116	        HpeDomNode *c = NULL;
   4117	        if (cur->type == HPE_NODE_ELEMENT) {
   4118	            const char *aid = hpe_dom_attr(cur, "id");
   4119	            if (aid && strcmp(aid, id) == 0) {
   4120	                /* found: print own subtree text */
   4121	                HpeDomNode *tstack[256] = {0};
   4122	                int tsp = 0;
   4123	                tstack[tsp++] = cur;
   4124	                while (tsp > 0) {
   4125	                    HpeDomNode *t = tstack[--tsp];
   4126	                    HpeDomNode *tc = NULL;
   4127	                    if (t->type == HPE_NODE_TEXT && t->text)
   4128	                        fprintf(stdout, "%s", t->text);
   4129	                    for (tc = t->first_child; tc; tc = tc->next_sibling)
   4130	                        if (tsp < 256)
   4131	                            tstack[tsp++] = tc;
   4132	                }
   4133	                fprintf(stdout, "\n");
   4134	                return;
   4135	            }
   4136	        }
   4137	        for (c = cur->first_child; c; c = c->next_sibling)
   4138	            if (sp < 256)
   4139	                stack[sp++] = c;
   4140	    }
  ```

- **L4124–4132** · `while` · 9 行 · 嵌套1 · 函数 `print_text_by_id`

  ```c
   4124	                while (tsp > 0) {
   4125	                    HpeDomNode *t = tstack[--tsp];
   4126	                    HpeDomNode *tc = NULL;
   4127	                    if (t->type == HPE_NODE_TEXT && t->text)
   4128	                        fprintf(stdout, "%s", t->text);
   4129	                    for (tc = t->first_child; tc; tc = tc->next_sibling)
   4130	                        if (tsp < 256)
   4131	                            tstack[tsp++] = tc;
   4132	                }
  ```

- **L4129–4131** · `for` · 3 行 · 嵌套2 · 函数 `print_text_by_id` ⚠ 嵌套2层

  ```c
   4129	                    for (tc = t->first_child; tc; tc = tc->next_sibling)
   4130	                        if (tsp < 256)
   4131	                            tstack[tsp++] = tc;
  ```

- **L4137–4139** · `for` · 3 行 · 嵌套1 · 函数 `print_text_by_id`

  ```c
   4137	        for (c = cur->first_child; c; c = c->next_sibling)
   4138	            if (sp < 256)
   4139	                stack[sp++] = c;
  ```

#### `src/hope_anim.c`（23 个）

- **L106–109** · `for` · 4 行 · 嵌套0 · 函数 `anim_state_find`

  ```c
    106	    for (i = 0; i < w->count; i++) {
    107	        if (w->nodes[i].used && w->nodes[i].node == node)
    108	            return &w->nodes[i];
    109	    }
  ```

- **L163–169** · `for` · 7 行 · 嵌套0 · 函数 `anim_prune_detached`

  ```c
    163	    for (i = 0; i < w->count; i++) {
    164	        HpeAnimNodeState *st = &w->nodes[i];
    165	        if (!st->used)
    166	            continue;
    167	        if (!st->node || (!st->node->parent && st->node != engine->doc))
    168	            st->used = 0;
    169	    }
  ```

- **L194–207** · `for` · 14 行 · 嵌套0 · 函数 `anim_evaluate_active`

  ```c
    194	    for (i = 0; i < w->count && !active; i++) {
    195	        HpeAnimNodeState *st = &w->nodes[i];
    196	        if (!st->used)
    197	            continue;
    198	        for (j = 0; j < HPE_ANIM_MAX && !active; j++) {
    199	            if (st->runs[j].used && since < run_total_time(&st->runs[j]) - 1e-4)
    200	                active = 1;
    201	        }
    202	        for (j = 0; j < HPE_TRANS_MAX && !active; j++) {
    203	            if (st->trans[j].used &&
    204	                since < st->trans[j].start + (double)st->trans[j].duration - 1e-4)
    205	                active = 1;
    206	        }
    207	    }
  ```

- **L198–201** · `for` · 4 行 · 嵌套1 · 函数 `anim_evaluate_active`

  ```c
    198	        for (j = 0; j < HPE_ANIM_MAX && !active; j++) {
    199	            if (st->runs[j].used && since < run_total_time(&st->runs[j]) - 1e-4)
    200	                active = 1;
    201	        }
  ```

- **L202–206** · `for` · 5 行 · 嵌套1 · 函数 `anim_evaluate_active`

  ```c
    202	        for (j = 0; j < HPE_TRANS_MAX && !active; j++) {
    203	            if (st->trans[j].used &&
    204	                since < st->trans[j].start + (double)st->trans[j].duration - 1e-4)
    205	                active = 1;
    206	        }
  ```

- **L208–216** · `for` · 9 行 · 嵌套0 · 函数 `anim_evaluate_active`

  ```c
    208	    for (i = 0; i < w->count; i++) {
    209	        HpeAnimNodeState *st = &w->nodes[i];
    210	        if (!st->used)
    211	            continue;
    212	        for (j = 0; j < HPE_TRANS_MAX; j++) {
    213	            if (st->trans[j].used && hpe_anim_prop_is_layout(st->trans[j].prop))
    214	                need = HPE_REFLOW_LAYOUT;
    215	        }
    216	    }
  ```

- **L212–215** · `for` · 4 行 · 嵌套1 · 函数 `anim_evaluate_active`

  ```c
    212	        for (j = 0; j < HPE_TRANS_MAX; j++) {
    213	            if (st->trans[j].used && hpe_anim_prop_is_layout(st->trans[j].prop))
    214	                need = HPE_REFLOW_LAYOUT;
    215	        }
  ```

- **L239–244** · `for` · 6 行 · 嵌套0 · 函数 `trans_for`

  ```c
    239	    for (i = 0; i < s->transition_count && i < HPE_TRANS_MAX; i++) {
    240	        if (s->transitions[i].prop == prop)
    241	            return &s->transitions[i];
    242	        if (s->transitions[i].prop == HPE_AP_ALL)
    243	            all = &s->transitions[i];
    244	    }
  ```

- **L289–323** · `for` · 35 行 · 嵌套0 · 函数 `anim_start_transitions` ⚠ 长体35行

  ```c
    289	    for (prop = 1; prop < HPE_AP_COUNT; prop++) {
    290	        const HpeTransition *t = trans_for(style, prop);
    291	        HpeAnimTransRun *run = NULL;
    292	        HpeAnimValue probe = {0};
    293	        int i = 0, slot = -1;
    294	
    295	        if (!t)
    296	            continue;
    297	        if (anim_value_equal(&st->prev[prop], &target[prop]))
    298	            continue;
    299	        if (!hpe_anim_value_lerp(&st->prev[prop], &target[prop], 0.0f, &probe))
    300	            continue;
    301	        for (i = 0; i < HPE_TRANS_MAX && slot < 0; i++) {
    302	            if (!st->trans[i].used)
    303	                slot = i;
    304	            else if (st->trans[i].prop == prop)
    305	                slot = i;
    306	        }
    307	        if (slot < 0)
    308	            continue;
    309	        run = &st->trans[slot];
    310	        run->used = 1;
    311	        run->prop = prop;
    312	        run->start = w->clock + (double)t->delay;
    313	        run->duration = t->duration;
    314	        run->easing = t->easing;
    315	        run->from = st->prev[prop];
    316	        run->to = target[prop];
    317	        if (hpe_anim_prop_is_layout(prop)) {
    318	            engine->anim.reflow_need = HPE_REFLOW_LAYOUT;
    319	            engine->anim.layout_sticky = 1;
    320	        } else if (engine->anim.reflow_need < HPE_REFLOW_PAINT) {
    321	            engine->anim.reflow_need = HPE_REFLOW_PAINT;
    322	        }
    323	    }
  ```

- **L301–306** · `for` · 6 行 · 嵌套1 · 函数 `anim_start_transitions`

  ```c
    301	        for (i = 0; i < HPE_TRANS_MAX && slot < 0; i++) {
    302	            if (!st->trans[i].used)
    303	                slot = i;
    304	            else if (st->trans[i].prop == prop)
    305	                slot = i;
    306	        }
  ```

- **L340–360** · `for` · 21 行 · 嵌套0 · 函数 `anim_sync_runs`

  ```c
    340	    for (i = 0; i < style->anim_count && i < HPE_ANIM_MAX; i++) {
    341	        const HpeAnimDecl *decl = &style->anims[i];
    342	        int have = 0;
    343	        if (!decl->name[0])
    344	            continue;
    345	        for (j = 0; j < HPE_ANIM_MAX; j++) {
    346	            if (st->runs[j].used && !strcmp(st->runs[j].name, decl->name))
    347	                have = 1;
    348	        }
    349	        if (have)
    350	            continue;
    351	        for (j = 0; j < HPE_ANIM_MAX && !have; j++) {
    352	            if (!st->runs[j].used) {
    353	                st->runs[j].used = 1;
    354	                snprintf(st->runs[j].name, sizeof(st->runs[j].name), "%s", decl->name);
    355	                st->runs[j].start = w->clock + (double)decl->delay;
    356	                st->runs[j].decl = *decl;
    357	                have = 1;
    358	            }
    359	        }
    360	    }
  ```

- **L345–348** · `for` · 4 行 · 嵌套1 · 函数 `anim_sync_runs`

  ```c
    345	        for (j = 0; j < HPE_ANIM_MAX; j++) {
    346	            if (st->runs[j].used && !strcmp(st->runs[j].name, decl->name))
    347	                have = 1;
    348	        }
  ```

- **L351–359** · `for` · 9 行 · 嵌套1 · 函数 `anim_sync_runs`

  ```c
    351	        for (j = 0; j < HPE_ANIM_MAX && !have; j++) {
    352	            if (!st->runs[j].used) {
    353	                st->runs[j].used = 1;
    354	                snprintf(st->runs[j].name, sizeof(st->runs[j].name), "%s", decl->name);
    355	                st->runs[j].start = w->clock + (double)decl->delay;
    356	                st->runs[j].decl = *decl;
    357	                have = 1;
    358	            }
    359	        }
  ```

- **L361–371** · `for` · 11 行 · 嵌套0 · 函数 `anim_sync_runs`

  ```c
    361	    for (i = 0; i < HPE_ANIM_MAX; i++) {
    362	        int keep = 0;
    363	        if (!st->runs[i].used)
    364	            continue;
    365	        for (j = 0; j < style->anim_count && j < HPE_ANIM_MAX; j++) {
    366	            if (!strcmp(st->runs[i].name, style->anims[j].name))
    367	                keep = 1;
    368	        }
    369	        if (!keep)
    370	            st->runs[i].used = 0;
    371	    }
  ```

- **L365–368** · `for` · 4 行 · 嵌套1 · 函数 `anim_sync_runs`

  ```c
    365	        for (j = 0; j < style->anim_count && j < HPE_ANIM_MAX; j++) {
    366	            if (!strcmp(st->runs[i].name, style->anims[j].name))
    367	                keep = 1;
    368	        }
  ```

- **L390–403** · `for` · 14 行 · 嵌套0 · 函数 `kf_bounds`

  ```c
    390	    for (i = 0; i < kf->stop_count; i++) {
    391	        const HpeKeyframeStop *stop = &kf->stops[i];
    392	        if (!stop->decl || !stop_declares(stop->decl, prop))
    393	            continue;
    394	        if (stop->pct <= u * 100.0f + 1e-4f && (!*lo || stop->pct >= *lo_pct)) {
    395	            *lo = stop->decl;
    396	            *lo_pct = stop->pct;
    397	        }
    398	        if (stop->pct >= u * 100.0f - 1e-4f && (!*hi || stop->pct <= *hi_pct)) {
    399	            *hi = stop->decl;
    400	            *hi_pct = stop->pct;
    401	        }
    402	        found = 1;
    403	    }
  ```

- **L491–500** · `for` · 10 行 · 嵌套0 · 函数 `anim_apply_run`

  ```c
    491	    for (prop = 1; prop < HPE_AP_COUNT; prop++) {
    492	        HpeAnimValue v = {0};
    493	        if (!anim_eval_kf_prop(engine, run, prop, u, &v))
    494	            continue;
    495	        if (!v.valid)
    496	            continue;
    497	        hpe_anim_value_set(style, prop, &v);
    498	        if (hpe_anim_prop_is_layout(prop))
    499	            *layout_hit = 1;
    500	    }
  ```

- **L530–553** · `for` · 24 行 · 嵌套0 · 函数 `anim_apply_trans`

  ```c
    530	    for (i = 0; i < HPE_TRANS_MAX; i++) {
    531	        HpeAnimTransRun *run = &st->trans[i];
    532	        HpeAnimValue v = {0};
    533	        double local = 0;
    534	        float p = 0;
    535	        if (!run->used)
    536	            continue;
    537	        local = w->clock - run->start;
    538	        if (local >= (double)run->duration && run->duration > 0.0f) {
    539	            run->used = 0; /* done: the target values already sit in the style */
    540	            continue;
    541	        }
    542	        if (run->duration <= 0.0f) {
    543	            hpe_anim_value_set(style, run->prop, &run->to);
    544	            run->used = 0;
    545	            continue;
    546	        }
    547	        p = hpe_easing_solve(&run->easing, local < 0.0 ? 0.0f : (float)(local / run->duration));
    548	        if (!hpe_anim_value_lerp(&run->from, &run->to, p, &v))
    549	            v = p < 0.5f ? run->from : run->to;
    550	        hpe_anim_value_set(style, run->prop, &v);
    551	        if (hpe_anim_prop_is_layout(run->prop))
    552	            layout_hit = 1;
    553	    }
  ```

- **L575–576** · `for` · 2 行 · 嵌套0 · 函数 `anim_apply`

  ```c
    575	    for (i = 0; i < HPE_AP_COUNT; i++)
    576	        hpe_anim_value_get(style, i, &target[i]);
  ```

- **L582–585** · `for` · 4 行 · 嵌套0 · 函数 `anim_apply`

  ```c
    582	    for (i = 0; i < HPE_ANIM_MAX; i++) {
    583	        if (st->runs[i].used)
    584	            anim_apply_run(engine, &st->runs[i], style, &layout_hit);
    585	    }
  ```

- **L672–682** · `for` · 11 行 · 嵌套0 · 函数 `anim_find_by_id`

  ```c
    672	    for (child = node; child; child = child->next_sibling) {
    673	        HpeDomNode *sub = NULL;
    674	        if (child->type == HPE_NODE_ELEMENT) {
    675	            const char *v = hpe_dom_attr(child, "id");
    676	            if (v && !strcmp(v, id))
    677	                return child;
    678	        }
    679	        sub = anim_find_by_id(child->first_child, id);
    680	        if (sub)
    681	            return sub;
    682	    }
  ```

- **L696–700** · `for` · 5 行 · 嵌套0 · 函数 `anim_box_for`

  ```c
    696	    for (child = box->first_child; child; child = child->next) {
    697	        HpeBox *hit = anim_box_for(child, node);
    698	        if (hit)
    699	            return hit;
    700	    }
  ```

- **L715–716** · `for` · 2 行 · 嵌套0 · 函数 `anim_trace_boxes`

  ```c
    715	    for (child = box->first_child; child; child = child->next)
    716	        anim_trace_boxes(child);
  ```

#### `src/hope_chrome.c`（23 个）

- **L172–179** · `while` · 8 行 · 嵌套0 · 函数 `addr_width_to`

  ```c
    172	    while (i < index) {
    173	        uint32_t cp = 0;
    174	        int n = hpe_utf8_next(text + i, &cp);
    175	        if (n <= 0)
    176	            break;
    177	        w += hpe_font_advance(font, cp);
    178	        i += n;
    179	    }
  ```

- **L202–213** · `while` · 12 行 · 嵌套0 · 函数 `addr_index_at`

  ```c
    202	    while (i < engine->addr_len) {
    203	        uint32_t cp = 0;
    204	        int n = hpe_utf8_next(engine->addr + i, &cp);
    205	        float adv = 0;
    206	        if (n <= 0)
    207	            break;
    208	        adv = hpe_font_advance(L->font, cp);
    209	        if (tx < w + adv * 0.5f)
    210	            return i;
    211	        w += adv;
    212	        i += n;
    213	    }
  ```

- **L400–405** · `while` · 6 行 · 嵌套0 · 函数 `addr_word_left`

  ```c
    400	    while (j > 0) { /* skip the delimiters before the word */
    401	        int k = addr_prev_index(text, j);
    402	        if (is_word_cp(cp_at(text, k)))
    403	            break;
    404	        j = k;
    405	    }
  ```

- **L406–411** · `while` · 6 行 · 嵌套0 · 函数 `addr_word_left`

  ```c
    406	    while (j > 0) {
    407	        int k = addr_prev_index(text, j);
    408	        if (!is_word_cp(cp_at(text, k)))
    409	            break;
    410	        j = k;
    411	    }
  ```

- **L432–436** · `while` · 5 行 · 嵌套0 · 函数 `addr_word_right`

  ```c
    432	    while (j < len) { /* skip the delimiters after the word */
    433	        if (is_word_cp(cp_at(text, j)))
    434	            break;
    435	        j = addr_next_index(text, j, len);
    436	    }
  ```

- **L437–441** · `while` · 5 行 · 嵌套0 · 函数 `addr_word_right`

  ```c
    437	    while (j < len) {
    438	        if (!is_word_cp(cp_at(text, j)))
    439	            break;
    440	        j = addr_next_index(text, j, len);
    441	    }
  ```

- **L474–479** · `while` · 6 行 · 嵌套0 · 函数 `addr_word_at`

  ```c
    474	    while (a > 0) {
    475	        int k = addr_prev_index(text, a);
    476	        if (is_word_cp(cp_at(text, k)) != word)
    477	            break;
    478	        a = k;
    479	    }
  ```

- **L480–484** · `while` · 5 行 · 嵌套0 · 函数 `addr_word_at`

  ```c
    480	    while (b < len) {
    481	        if (is_word_cp(cp_at(text, b)) != word)
    482	            break;
    483	        b = addr_next_index(text, b, len);
    484	    }
  ```

- **L584–585** · `while` · 2 行 · 嵌套0 · 函数 `addr_insert_at_caret`

  ```c
    584	        while (copy > 0 && ((unsigned char)text[copy] & 0xC0) == 0x80)
    585	            copy--;
  ```

- **L615–620** · `while` · 6 行 · 嵌套0 · 函数 `sanitize_paste`

  ```c
    615	    while (*p) {
    616	        unsigned char c = *p++;
    617	        if (c < 32 || c == 127)
    618	            continue; /* CR/LF/TAB and other control chars are dropped */
    619	        out[n++] = (char)c;
    620	    }
  ```

- **L622–623** · `while` · 2 行 · 嵌套0 · 函数 `sanitize_paste`

  ```c
    622	    while (n > 0 && out[n - 1] == ' ')
    623	        out[--n] = '\0';
  ```

- **L624–625** · `while` · 2 行 · 嵌套0 · 函数 `sanitize_paste`

  ```c
    624	    while (start < n && out[start] == ' ')
    625	        start++;
  ```

- **L737–746** · `for` · 10 行 · 嵌套0 · 函数 `nav_paint_arrow`

  ```c
    737	    for (row = 0; row < rows; row++) {
    738	        /* |dy| = 0 on the middle row and 1 at the two tips, so the filled span
    739	         * is widest in the middle and closes to a point at either tip */
    740	        float dyf = fabsf((float)row + 0.5f - hh) / hh;
    741	        float span = hw * (1.0f - dyf);
    742	        /* the vertical base edge sits opposite the apex */
    743	        float x0 = dir < 0 ? cx + hw * 0.5f - span : cx - hw * 0.5f;
    744	        hpe_fill_rect_i(pm, (int)floorf(x0), (int)(cy - hh) + row,
    745	                        (int)ceilf(span) + 1, 1, color);
    746	    }
  ```

- **L798–799** · `for` · 2 行 · 嵌套0 · 函数 `nav_paint_all`

  ```c
    798	    for (i = 0; i < NAV_BTN_COUNT; i++)
    799	        nav_paint_button(engine, pm, i);
  ```

- **L847–848** · `while` · 2 行 · 嵌套0 · 函数 `tab_title_of`

  ```c
    847	    while (p > t->path && p[-1] != '/' && p[-1] != '\\')
    848	        p--;
  ```

- **L862–870** · `while` · 9 行 · 嵌套0 · 函数 `tab_title_fit`

  ```c
    862	    while (len > 0 && hpe_font_measure(font, buf, len) > max_w) {
    863	        uint32_t cp = 0;
    864	        int k = hpe_utf8_next(buf + len - 1, &cp); /* step back one code point */
    865	        len -= k > 0 ? k : 1;
    866	        while (len > 0 && ((unsigned char)buf[len - 1]) >= 0x80 &&
    867	               ((unsigned char)buf[len - 1]) < 0xC0)
    868	            len--; /* drop continuation bytes */
    869	        buf[len] = '\0';
    870	    }
  ```

- **L866–868** · `while` · 3 行 · 嵌套1 · 函数 `tab_title_fit`

  ```c
    866	        while (len > 0 && ((unsigned char)buf[len - 1]) >= 0x80 &&
    867	               ((unsigned char)buf[len - 1]) < 0xC0)
    868	            len--; /* drop continuation bytes */
  ```

- **L891–904** · `for` · 14 行 · 嵌套0 · 函数 `tab_paint_all`

  ```c
    891	    for (i = 0; i < engine->tab_count; i++) {
    892	        HpeRect r = tab_rect(i);
    893	        char title[TAB_TITLE_MAX] = {0};
    894	        float asc = hpe_font_ascent(font), desc = hpe_font_descent(font);
    895	        float baseline = r.y + (r.h + asc - desc) * 0.5f;
    896	        float text_x = r.x + 8.0f;
    897	        float close_x = 0;
    898	        hpe_fill_rect(pm, r, i == engine->tab_active ? active_bg : idle_bg);
    899	        tab_title_of(&engine->tabs[i], title, sizeof(title));
    900	        close_x = r.x + r.w - HPE_TAB_CLOSE_W;
    901	        tab_title_fit(font, title, close_x - text_x - 4.0f);
    902	        draw_run(pm, font, title, (int)strlen(title), text_x, baseline, text_color);
    903	        draw_run(pm, font, "\xC3\x97", 2, close_x + 2.0f, baseline, close_color);
    904	    }
  ```

- **L1164–1168** · `for` · 5 行 · 嵌套0 · 函数 `nav_btn_at`

  ```c
   1164	    for (i = 0; i < NAV_BTN_COUNT; i++) {
   1165	        HpeRect r = nav_btn_rect(engine, i);
   1166	        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
   1167	            return i;
   1168	    }
  ```

- **L1216–1223** · `for` · 8 行 · 嵌套0 · 函数 `tab_hit`

  ```c
   1216	    for (i = 0; i < engine->tab_count; i++) {
   1217	        HpeRect r = tab_rect(i);
   1218	        if (x >= r.x && x <= r.x + r.w) {
   1219	            if (x >= r.x + r.w - HPE_TAB_CLOSE_W)
   1220	                *close = 1;
   1221	            return i;
   1222	        }
   1223	    }
  ```

- **L1414–1415** · `while` · 2 行 · 嵌套0 · 函数 `normalize_input`

  ```c
   1414	    while (*start == ' ' || *start == '\t')
   1415	        start++;
  ```

- **L1419–1420** · `while` · 2 行 · 嵌套0 · 函数 `normalize_input`

  ```c
   1419	    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n'))
   1420	        s[--n] = '\0';
  ```

- **L1543–1544** · `while` · 2 行 · 嵌套0 · 函数 `hpe_engine_ime_compose`

  ```c
   1543	        while (n > 0 && ((unsigned char)utf8[n] & 0xC0) == 0x80)
   1544	            n--;
  ```

#### `src/hope_details.c`（1 个）

- **L37–46** · `for` · 10 行 · 嵌套0 · 函数 `hpe_details_owner`

  ```c
     37	    for (n = node; n; n = n->parent) {
     38	        if (hpe_details_is_summary(n)) {
     39	            HpeDomNode *p = n->parent;
     40	            return (p && p->type == HPE_NODE_ELEMENT && p->tag &&
     41	                    !strcmp(p->tag, "details")) ? p : NULL;
     42	        }
     43	        /* stop if we climbed past the owning details without seeing a summary */
     44	        if (n->type == HPE_NODE_ELEMENT && n->tag && !strcmp(n->tag, "details"))
     45	            return NULL;
     46	    }
  ```

#### `src/hope_form.c`（20 个）

- **L91–95** · `for` · 5 行 · 嵌套0 · 函数 `selected_option`

  ```c
     91	    for (c = node->first_child; c; c = c->next_sibling) {
     92	        if (c->type == HPE_NODE_ELEMENT && c->tag && !strcmp(c->tag, "option") &&
     93	            hpe_dom_attr(c, "selected"))
     94	            return c;
     95	    }
  ```

- **L105–111** · `for` · 7 行 · 嵌套0 · 函数 `append_child_text`

  ```c
    105	    for (c = node->first_child; c; c = c->next_sibling) {
    106	        if (c->type != HPE_NODE_TEXT || !c->text)
    107	            continue;
    108	        *len += snprintf(out + *len, (size_t)(cap - *len > 0 ? cap - *len : 0), "%s", c->text);
    109	        if (*len >= cap)
    110	            break;
    111	    }
  ```

- **L176–180** · `while` · 5 行 · 嵌套0 · 函数 `remove_children`

  ```c
    176	    while (node->first_child) {
    177	        HpeDomNode *c = node->first_child;
    178	        node->first_child = c->next_sibling;
    179	        hpe_dom_free(c);
    180	    }
  ```

- **L190–197** · `for` · 8 行 · 嵌套0 · 函数 `select_pick`

  ```c
    190	    for (c = select->first_child; c; c = c->next_sibling) {
    191	        if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
    192	            continue;
    193	        if (c == opt)
    194	            hpe_dom_set_attr(c, "selected", "");
    195	        else
    196	            hpe_dom_remove_attr(c, "selected");
    197	    }
  ```

- **L224–233** · `for` · 10 行 · 嵌套0 · 函数 `hpe_form_value_set`

  ```c
    224	        for (c = node->first_child; c; c = c->next_sibling) {
    225	            const char *ov = NULL;
    226	            if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
    227	                continue;
    228	            ov = hpe_dom_attr(c, "value");
    229	            if ((ov && !strcmp(ov, v)) || (!ov && c->text && !strcmp(c->text, v))) {
    230	                select_pick(node, c);
    231	                return;
    232	            }
    233	        }
  ```

- **L282–285** · `for` · 4 行 · 嵌套0 · 函数 `hpe_form_owner`

  ```c
    282	    for (n = node ? node->parent : NULL; n; n = n->parent) {
    283	        if (n->type == HPE_NODE_ELEMENT && n->tag && !strcmp(n->tag, "form"))
    284	            return (HpeDomNode *)n;
    285	    }
  ```

- **L309–314** · `for` · 6 行 · 嵌套0 · 函数 `record_one_default`

  ```c
    309	        for (c = n->first_child; c; c = c->next_sibling) {
    310	            if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
    311	                continue;
    312	            if (!hpe_dom_attr(c, DEFSEL_ATTR))
    313	                hpe_dom_set_attr(c, DEFSEL_ATTR, hpe_dom_attr(c, "selected") ? "1" : "0");
    314	        }
  ```

- **L323–328** · `while` · 6 行 · 嵌套0 · 函数 `record_walk`

  ```c
    323	    while (n) {
    324	        record_one_default(n);
    325	        if (n->first_child)
    326	            record_walk(n->first_child);
    327	        n = n->next_sibling;
    328	    }
  ```

- **L363–371** · `for` · 9 行 · 嵌套0 · 函数 `reset_one`

  ```c
    363	        for (c = n->first_child; c; c = c->next_sibling) {
    364	            if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
    365	                continue;
    366	            defsel = hpe_dom_attr(c, DEFSEL_ATTR);
    367	            if (defsel && defsel[0] == '1')
    368	                hpe_dom_set_attr(c, "selected", "");
    369	            else
    370	                hpe_dom_remove_attr(c, "selected");
    371	        }
  ```

- **L380–386** · `while` · 7 行 · 嵌套0 · 函数 `reset_walk`

  ```c
    380	    while (n) {
    381	        if (hpe_form_kind(n) != HPE_FK_OTHER && (!form || hpe_form_owner(n) == form))
    382	            reset_one(n);
    383	        if (n->first_child)
    384	            reset_walk(n->first_child, form);
    385	        n = n->next_sibling;
    386	    }
  ```

- **L489–499** · `while` · 11 行 · 嵌套0 · 函数 `radio_walk_exclusive`

  ```c
    489	    while (n) {
    490	        if (n != keep && n->tag && !strcmp(n->tag, "input")) {
    491	            const char *t = hpe_dom_attr(n, "type");
    492	            const char *on = hpe_dom_attr(n, "name");
    493	            if (t && on && !strcmp(t, "radio") && !strcmp(on, name))
    494	                hpe_form_checked_set(n, 0);
    495	        }
    496	        if (n->first_child)
    497	            radio_walk_exclusive(n->first_child, keep, name);
    498	        n = n->next_sibling;
    499	    }
  ```

- **L517–518** · `while` · 2 行 · 嵌套0 · 函数 `radio_exclusive`

  ```c
    517	    while (scope->parent && scope->parent->type == HPE_NODE_ELEMENT)
    518	        scope = scope->parent;
  ```

- **L531–532** · `while` · 2 行 · 嵌套0 · 函数 `first_option`

  ```c
    531	    while (c && !(c->type == HPE_NODE_ELEMENT && c->tag && !strcmp(c->tag, "option")))
    532	        c = c->next_sibling;
  ```

- **L542–543** · `while` · 2 行 · 嵌套0 · 函数 `next_option`

  ```c
    542	    while (c && !(c->type == HPE_NODE_ELEMENT && c->tag && !strcmp(c->tag, "option")))
    543	        c = c->next_sibling;
  ```

- **L573–584** · `while` · 12 行 · 嵌套0 · 函数 `find_by_id`

  ```c
    573	    while (n) {
    574	        HpeDomNode *hit = NULL;
    575	        const char *aid = hpe_dom_attr(n, "id");
    576	        if (aid && !strcmp(aid, id))
    577	            return n;
    578	        if (n->first_child) {
    579	            hit = find_by_id(n->first_child, id);
    580	            if (hit)
    581	                return hit;
    582	        }
    583	        n = n->next_sibling;
    584	    }
  ```

- **L600–601** · `while` · 2 行 · 嵌套0 · 函数 `label_target`

  ```c
    600	        while (doc->parent)
    601	            doc = doc->parent;
  ```

- **L606–614** · `for` · 9 行 · 嵌套0 · 函数 `label_target`

  ```c
    606	    for (c = label->first_child; c; c = c->next_sibling) {
    607	        if (hpe_form_kind(c) != HPE_FK_OTHER)
    608	            return c;
    609	        if (c->first_child) {
    610	            HpeDomNode *deep = label_target(c);
    611	            if (deep)
    612	                return deep;
    613	        }
    614	    }
  ```

- **L659–669** · `while` · 11 行 · 嵌套0 · 函数 `box_for_node`

  ```c
    659	    while (root) {
    660	        HpeBox *hit = NULL;
    661	        if (root->node == node)
    662	            return root;
    663	        if (root->first_child) {
    664	            hit = box_for_node(root->first_child, node);
    665	            if (hit)
    666	                return hit;
    667	        }
    668	        root = root->next;
    669	    }
  ```

- **L787–788** · `while` · 2 行 · 嵌套0 · 函数 `utf8_prev_off`

  ```c
    787	    while (pos > 0 && ((unsigned char)s[pos - 1] & 0xC0) == 0x80)
    788	        pos--;
  ```

- **L986–992** · `while` · 7 行 · 嵌套0 · 函数 `install_walk`

  ```c
    986	    while (n) {
    987	        inject_button_label(n);
    988	        record_one_default(n);
    989	        if (n->first_child)
    990	            install_walk(n->first_child);
    991	        n = n->next_sibling;
    992	    }
  ```

#### `src/hope_sel.c`（16 个）

- **L79–83** · `for` · 5 行 · 嵌套0 · 函数 `sel_hit_box`

  ```c
     79	    for (child = box->first_child; child; child = child->next) {
     80	        r = sel_hit_box(child, x, y);
     81	        if (r)
     82	            return r;
     83	    }
  ```

- **L109–113** · `for` · 5 行 · 嵌套0 · 函数 `sel_run_owner`

  ```c
    109	    for (child = box->first_child; child; child = child->next) {
    110	        r = sel_run_owner(child, run);
    111	        if (r)
    112	            return r;
    113	    }
  ```

- **L134–143** · `while` · 10 行 · 嵌套0 · 函数 `sel_run_boff`

  ```c
    134	    while (p < end) {
    135	        uint32_t cp = 0;
    136	        int k = hpe_utf8_next(p, &cp);
    137	        float w = k > 0 ? hpe_font_advance(run->font, cp) : 0.0f;
    138	        if (x <= fx + acc + w * 0.5f)
    139	            break;
    140	        acc += w;
    141	        boff += k > 0 ? k : 1;
    142	        p += k > 0 ? k : 1;
    143	    }
  ```

- **L163–167** · `for` · 5 行 · 嵌套0 · 函数 `sel_caret_at`

  ```c
    163	    for (i = 0; i < box->line_count; i++) {
    164	        line = &box->lines[i];
    165	        if (y < line->y + line->height && line->run_count > 0)
    166	            break;
    167	    }
  ```

- **L170–187** · `for` · 18 行 · 嵌套0 · 函数 `sel_caret_at`

  ```c
    170	    for (r = 0; r < line->run_count; r++) {
    171	        HpeTextRun *run = &line->runs[r];
    172	        HpeBox *owner = NULL;
    173	        float fx = 0;
    174	        if (run->atomic || !run->font || !run->text)
    175	            continue;
    176	        fx = box->content_box.x + run->x;
    177	        if (x > fx + run->width)
    178	            continue;
    179	        owner = sel_run_owner(box, run);
    180	        if (!owner || !owner->text)
    181	            continue;
    182	        out->node = owner->node;
    183	        out->off = (int)(run->text - owner->text) + sel_run_boff(run, x, fx);
    184	        if (out->off > owner->text_len)
    185	            out->off = owner->text_len;
    186	        return 1;
    187	    }
  ```

- **L189–198** · `for` · 10 行 · 嵌套0 · 函数 `sel_caret_at`

  ```c
    189	    for (r = line->run_count - 1; r >= 0; r--) {
    190	        HpeBox *owner = sel_run_owner(box, &line->runs[r]);
    191	        if (owner && owner->text) {
    192	            out->node = owner->node;
    193	            out->off = (int)(line->runs[r].text - owner->text) + line->runs[r].len;
    194	            if (out->off > owner->text_len)
    195	                out->off = owner->text_len;
    196	            return 1;
    197	        }
    198	    }
  ```

- **L243–244** · `while` · 2 行 · 嵌套0 · 函数 `sel_word_range`

  ```c
    243	    while (s > 0 && !sel_is_sep((unsigned char)text[s - 1]))
    244	        s--;
  ```

- **L245–246** · `while` · 2 行 · 嵌套0 · 函数 `sel_word_range`

  ```c
    245	    while (e < len && !sel_is_sep((unsigned char)text[e]))
    246	        e++;
  ```

- **L279–281** · `for` · 3 行 · 嵌套0 · 函数 `sel_block_of`

  ```c
    279	    for (; box; box = box->parent)
    280	        if (box->kind == HPE_BOX_BLOCK || box->kind == HPE_BOX_INLINE_BLOCK)
    281	            return box;
  ```

- **L410–414** · `for` · 5 行 · 嵌套0 · 函数 `sel_text_first`

  ```c
    410	    for (child = box->first_child; child; child = child->next) {
    411	        r = sel_text_first(child);
    412	        if (r)
    413	            return r;
    414	    }
  ```

- **L435–436** · `for` · 2 行 · 嵌套0 · 函数 `sel_text_last`

  ```c
    435	    for (child = box->first_child; child; child = child->next)
    436	        sel_text_last(child, last);
  ```

- **L519–523** · `for` · 5 行 · 嵌套0 · 函数 `sel_map_order`

  ```c
    519	    for (child = root->first_child; child; child = child->next) {
    520	        int r = sel_map_order(child, a, f);
    521	        if (r)
    522	            return r;
    523	    }
  ```

- **L544–545** · `for` · 2 行 · 嵌套0 · 函数 `sel_map_walk`

  ```c
    544	    for (child = box->first_child; child; child = child->next)
    545	        sel_map_walk(engine, child, p1, p2, state);
  ```

- **L588–589** · `for` · 2 行 · 嵌套0 · 函数 `sel_map_walk_same`

  ```c
    588	    for (child = box->first_child; child; child = child->next)
    589	        sel_map_walk_same(engine, child, node, lo, hi);
  ```

- **L634–637** · `for` · 4 行 · 嵌套0 · 函数 `hpe_sel_prepare`

  ```c
    634	        for (i = 0; i < engine->sel_map_count && i < 6; i++)
    635	            fprintf(stderr, "  [%d] len=%d [%d,%d) \"%.20s\"\n", i,
    636	                    engine->sel_map[i].box->text_len, engine->sel_map[i].start,
    637	                    engine->sel_map[i].end, engine->sel_map[i].box->text);
  ```

- **L694–710** · `for` · 17 行 · 嵌套0 · 函数 `hpe_sel_copy`

  ```c
    694	    for (i = 0; i < engine->sel_map_count; i++) {
    695	        const HpePaintSelEntry *e = &engine->sel_map[i];
    696	        const HpeBox *blk = sel_block_of((HpeBox *)e->box);
    697	        size_t need = 0;
    698	        if (prev_block && blk != prev_block) {
    699	            buf = (char *)hpe_grow(buf, &cap, used + 2, 1);
    700	            if (buf)
    701	                buf[used++] = '\n';
    702	        }
    703	        prev_block = blk;
    704	        need = used + (size_t)(e->end - e->start) + 2;
    705	        buf = (char *)hpe_grow(buf, &cap, need, 1);
    706	        if (!buf)
    707	            break;
    708	        memcpy(buf + used, e->box->text + e->start, (size_t)(e->end - e->start));
    709	        used += (size_t)(e->end - e->start);
    710	    }
  ```

#### `src/main.c`（17 个）

- **L117–120** · `for` · 4 行 · 嵌套0 · 函数 `write_bmp`

  ```c
    117	    for (y = pm->height - 1; y >= 0; y--) {
    118	        const unsigned char *row = (const unsigned char *)pm->pixels + (size_t)y * pm->stride;
    119	        fwrite(row, 1, (size_t)pm->stride, f);
    120	    }
  ```

- **L519–547** · `for` · 29 行 · 嵌套0 · 函数 `parse_args`

  ```c
    519	    for (i = 1; i < argc; i++) {
    520	        if (!strcmp(argv[i], "--width") && i + 1 < argc) {
    521	            o->width = atoi(argv[++i]);
    522	        } else if (!strcmp(argv[i], "--height") && i + 1 < argc) {
    523	            o->height = atoi(argv[++i]);
    524	        } else if (!strcmp(argv[i], "--dump") && i + 1 < argc) {
    525	            o->dump = argv[++i];
    526	        } else if (!strcmp(argv[i], "--bench") && i + 1 < argc) {
    527	            o->bench = atoi(argv[++i]);
    528	        } else if (!strcmp(argv[i], "--chrome")) {
    529	            o->chrome = 1;
    530	        } else if (!strcmp(argv[i], "--js") && i + 1 < argc) {
    531	            return run_js_file(argv[++i], 0);
    532	        } else if (!strcmp(argv[i], "--module") && i + 1 < argc) {
    533	            return run_js_file(argv[++i], 1);
    534	        } else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
    535	            print_usage();
    536	            return 0;
    537	        } else if (!strcmp(argv[i], "--scroll-lines") && i + 1 < argc) {
    538	            o->scroll_lines = (float)atof(argv[++i]);
    539	        } else if (!strcmp(argv[i], "--elem-scroll") && i + 2 < argc) {
    540	            /* `--elem-scroll X Y LINES`: wheel over (X,Y) by LINES */
    541	            o->elem_scroll_x = atoi(argv[++i]);
    542	            o->elem_scroll_y = atoi(argv[++i]);
    543	            o->elem_scroll_lines = (float)atof(argv[++i]);
    544	        } else {
    545	            o->path = argv[i];
    546	        }
    547	    }
  ```

- **L615–616** · `for` · 2 行 · 嵌套0 · 函数 `synth_drag`

  ```c
    615	    for (i = 1; i <= 6; i++)
    616	        hpe_engine_mouse_move(engine, x1 + (x2 - x1) * i / 6, y);
  ```

- **L669–675** · `for` · 7 行 · 嵌套0 · 函数 `key_named`

  ```c
    669	    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
    670	        if (!strcmp(name, table[i].name)) {
    671	            *key = table[i].key;
    672	            *mods = table[i].mods;
    673	            return 1;
    674	        }
    675	    }
  ```

- **L693–699** · `while` · 7 行 · 嵌套0 · 函数 `synth_type`

  ```c
    693	    while (*p) {
    694	        int n = hpe_utf8_next(p, &cp);
    695	        if (n <= 0)
    696	            break;
    697	        hpe_engine_key(engine, (int)cp);
    698	        p += n;
    699	    }
  ```

- **L759–763** · `for` · 5 行 · 嵌套0 · 函数 `hook_addr_click`

  ```c
    759	    for (tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
    760	        int cx = 0, mods = 0;
    761	        if (sscanf(tok, "%d,%d", &cx, &mods) >= 1)
    762	            synth_click(engine, cx, ADDR_TEST_Y, mods);
    763	    }
  ```

- **L819–823** · `for` · 5 行 · 嵌套0 · 函数 `hook_addr_keys`

  ```c
    819	    for (tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
    820	        int key = 0, mods = 0;
    821	        if (key_named(tok, &key, &mods))
    822	            hpe_engine_key_mods(engine, key, mods);
    823	    }
  ```

- **L872–879** · `for` · 8 行 · 嵌套0 · 函数 `hook_test_click_at`

  ```c
    872	    for (tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
    873	        int cx = 0, cy = 0, btn = 0;
    874	        if (sscanf(tok, "%d,%d,%d", &cx, &cy, &btn) < 2)
    875	            continue;
    876	        hpe_engine_mouse_move(engine, cx, cy);
    877	        hpe_engine_mouse_event(engine, cx, cy, btn, 1);
    878	        hpe_engine_mouse_event(engine, cx, cy, btn, 0);
    879	    }
  ```

- **L904–905** · `for` · 2 行 · 嵌套0 · 函数 `hook_test_scrollbar_drag`

  ```c
    904	    for (i = 1; i <= steps; i++)
    905	        hpe_engine_mouse_move(engine, x, y0 + (y1 - y0) * i / steps);
  ```

- **L961–980** · `for` · 20 行 · 嵌套0 · 函数 `hook_test_events`

  ```c
    961	    for (tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
    962	        int arg = 0, dx = 0, dy = 0;
    963	        const char *colon = strchr(tok, ':');
    964	        if (colon)
    965	            arg = atoi(colon + 1);
    966	        if (!strncmp(tok, "keydown", 7))
    967	            hpe_engine_key_event(engine, arg, 0, 0, 0, 0);
    968	        else if (!strncmp(tok, "keyup", 5))
    969	            hpe_engine_key_event(engine, arg, 0, 0, 1, 0);
    970	        else if (!strncmp(tok, "keypress", 8))
    971	            hpe_engine_key_event(engine, arg, arg, 0, 2, 0);
    972	        else if (!strncmp(tok, "wheel", 5)) {
    973	            if (colon && sscanf(colon + 1, "%d,%d", &dx, &dy) >= 1)
    974	                hpe_engine_wheel_event(engine, px, py, dx, (float)dy / 48.0f, 0);
    975	        } else if (!strncmp(tok, "move", 4)) {
    976	            hpe_engine_mouse_move(engine, px, py);
    977	        } else if (!strncmp(tok, "scroll", 6)) {
    978	            hpe_engine_scroll_event(engine, NULL);
    979	        }
    980	    }
  ```

- **L1021–1026** · `for` · 6 行 · 嵌套0 · 函数 `report_meta`

  ```c
   1021	    for (li = 0; li < lc; li++) {
   1022	        const char *rel = "";
   1023	        const char *href = "";
   1024	        if (hpe_engine_link_at(engine, li, &rel, &href))
   1025	            printf("link[%d] rel=%s href=%s\n", li, rel, href);
   1026	    }
  ```

- **L1051–1059** · `for` · 9 行 · 嵌套0 · 函数 `report_cursor`

  ```c
   1051	    for (tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
   1052	        int cx = 0, cy = 0, cur = 0;
   1053	        if (sscanf(tok, "%d,%d", &cx, &cy) < 2)
   1054	            continue;
   1055	        hpe_engine_mouse_move(engine, cx, cy);
   1056	        cur = hpe_engine_page_cursor(engine);
   1057	        printf("cursor %d,%d %s\n", cx, cy,
   1058	               (cur >= 0 && cur <= HPE_CURSOR_NS_RESIZE) ? names[cur] : "?");
   1059	    }
  ```

- **L1063–1064** · `while` · 2 行 · 嵌套0 · 函数 `report_cursor`

  ```c
   1063	        while (hpe_time_seconds() - t0 < wait)
   1064	            hpe_engine_tick(engine);
  ```

- **L1086–1092** · `for` · 7 行 · 嵌套0 · 函数 `hook_test_nav_click`

  ```c
   1086	    for (tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
   1087	        int i = atoi(tok);
   1088	        /* CHROME_PAD 10 + i * (NAV_BTN_W 28 + NAV_BTN_GAP 4), centre of a 28px box */
   1089	        int x = 10 + i * 32 + 14;
   1090	        if (i >= 0 && i < 3)
   1091	            synth_click(engine, x, ADDR_TEST_Y, 0);
   1092	    }
  ```

- **L1116–1126** · `for` · 11 行 · 嵌套0 · 函数 `hook_test_page_sel`

  ```c
   1116	        for (tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
   1117	            int x = 0, y = 0;
   1118	            if (sscanf(tok, "%d,%d", &x, &y) >= 2) {
   1119	                if (first) {
   1120	                    hpe_engine_mouse_event(engine, x, y, 0, 1);
   1121	                    first = 0;
   1122	                } else {
   1123	                    hpe_engine_mouse_move(engine, x, y);
   1124	                }
   1125	            }
   1126	        }
  ```

- **L1165–1174** · `for` · 10 行 · 嵌套0 · 函数 `hook_test_tab`

  ```c
   1165	    for (tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
   1166	        int key = 0, mods = 0, index = 0;
   1167	        if (sscanf(tok, "switch:%d", &index) == 1) {
   1168	            if (!hpe_engine_tab_switch(engine, index))
   1169	                fprintf(stderr, "hope: tab switch to %d was rejected\n", index);
   1170	            continue;
   1171	        }
   1172	        if (key_named(tok, &key, &mods) && !hpe_engine_key_mods(engine, key, mods))
   1173	            fprintf(stderr, "hope: tab key %s was not consumed\n", tok);
   1174	    }
  ```

- **L1253–1254** · `for` · 2 行 · 嵌套0 · 函数 `run_headless`

  ```c
   1253	        for (n = 1; n < o->bench; n++)
   1254	            hpe_engine_render(engine);
  ```


### base 基础设施（24 个）

#### `src/base/hpe_util.c`（24 个）

- **L54–55** · `for` · 2 行 · 嵌套0 · 函数 `alloc_stats_report`

  ```c
     54	            for (n = g_alloc_ledger; n; n = n->next)
     55	                fprintf(stderr, "[hpe-alloc]   live block %p: %zu bytes\n", n->ptr, n->size);
  ```

- **L116–125** · `while` · 10 行 · 嵌套0 · 函数 `alloc_untrack`

  ```c
    116	    while (*pp) {
    117	        HpeAllocNode *dead = *pp;
    118	        if (dead->ptr == ptr) {
    119	            *pp = dead->next;
    120	            *size_out = dead->size;
    121	            free(dead);
    122	            return 1;
    123	        }
    124	        pp = &dead->next;
    125	    }
  ```

- **L270–271** · `while` · 2 行 · 嵌套0 · 函数 `hpe_grow`

  ```c
    270	    while (newcap < need)
    271	        newcap *= 2;
  ```

- **L303–308** · `while` · 6 行 · 嵌套0 · 函数 `hpe_str_ieq`

  ```c
    303	    while (*a && *b) {
    304	        if (hpe_ascii_lower((unsigned char)*a) != hpe_ascii_lower((unsigned char)*b))
    305	            return 0;
    306	        a++;
    307	        b++;
    308	    }
  ```

- **L324–329** · `for` · 6 行 · 嵌套0 · 函数 `hpe_str_ieq_n`

  ```c
    324	    for (i = 0; i < n; i++) {
    325	        if (hpe_ascii_lower((unsigned char)a[i]) != hpe_ascii_lower((unsigned char)b[i]))
    326	            return 0;
    327	        if (!a[i] || !b[i])
    328	            return 0;
    329	    }
  ```

- **L374–375** · `while` · 2 行 · 嵌套0 · 函数 `hpe_trim`

  ```c
    374	    while (*s && hpe_is_space(*s))
    375	        s++;
  ```

- **L377–378** · `while` · 2 行 · 嵌套0 · 函数 `hpe_trim`

  ```c
    377	    while (end > s && hpe_is_space(end[-1]))
    378	        end--;
  ```

- **L416–422** · `for` · 7 行 · 嵌套0 · 函数 `hpe_utf8_next`

  ```c
    416	    for (i = 1; i <= extra; i++) {
    417	        if ((p[i] & 0xC0) != 0x80) {
    418	            *cp = 0xFFFD;
    419	            return 1;
    420	        }
    421	        c = (c << 6) | (uint32_t)(p[i] & 0x3F);
    422	    }
  ```

- **L443–446** · `while` · 4 行 · 嵌套0 · 函数 `hpe_utf8_prev`

  ```c
    443	    while (cur > begin && ((unsigned char)*cur & 0xC0) == 0x80) {
    444	        cur--;
    445	        n++;
    446	    }
  ```

- **L596–601** · `for` · 6 行 · 嵌套0 · 函数 `len_unit_from_suffix`

  ```c
    596	    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
    597	        if (hpe_str_ieq(s, table[i].suffix)) {
    598	            *out = table[i].unit;
    599	            return 1;
    600	        }
    601	    }
  ```

- **L624–625** · `while` · 2 行 · 嵌套0 · 函数 `hpe_len_parse`

  ```c
    624	    while (*s && hpe_is_space(*s))
    625	        s++;
  ```

- **L638–639** · `while` · 2 行 · 嵌套0 · 函数 `hpe_len_parse`

  ```c
    638	    while (*end && hpe_is_space(*end))
    639	        end++;
  ```

- **L840–863** · `for` · 24 行 · 嵌套0 · 函数 `hpe_latin1_to_utf8`

  ```c
    840	    for (i = 0; i < len; i++) {
    841	        unsigned char c = (unsigned char)src[i];
    842	        uint32_t cp = 0;
    843	        if (c < 0x80) {
    844	            out[o++] = (char)c;
    845	            continue;
    846	        }
    847	        cp = c;
    848	        /* windows-1252 remaps 0x80..0x9F away from the C1 control range */
    849	        if (c >= 0x80 && c <= 0x9F) {
    850	            static const uint16_t cp1252[32] = {
    851	                0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
    852	                0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
    853	                0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
    854	                0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};
    855	            cp = cp1252[c - 0x80];
    856	        }
    857	        {
    858	            char tmp[4];
    859	            int n = hpe_utf8_encode(cp, tmp);
    860	            memcpy(out + o, tmp, (size_t)n);
    861	            o += (size_t)n;
    862	        }
    863	    }
  ```

- **L887–892** · `for` · 6 行 · 嵌套0 · 函数 `color_parse_hex_short`

  ```c
    887	    for (i = 0; i < (size_t)digits; i++) {
    888	        int h = hex_val(s[1 + i]);
    889	        if (h < 0)
    890	            return 0;
    891	        v[i] = h;
    892	    }
  ```

- **L917–923** · `for` · 7 行 · 嵌套0 · 函数 `color_parse_hex_long`

  ```c
    917	    for (i = 0; i < (size_t)digits; i += 2) {
    918	        int hi = hex_val(s[1 + i]);
    919	        int lo = hex_val(s[2 + i]);
    920	        if (hi < 0 || lo < 0)
    921	            return 0;
    922	        v[i / 2] = (uint8_t)(hi * 16 + lo);
    923	    }
  ```

- **L940–941** · `while` · 2 行 · 嵌套0 · 函数 `color_skip_seps`

  ```c
    940	    while (**pp == ' ' || **pp == ',' || **pp == '/')
    941	        (*pp)++;
  ```

- **L962–982** · `while` · 21 行 · 嵌套0 · 函数 `color_read_components`

  ```c
    962	    while (*p && *p != ')' && idx < 4) {
    963	        char *end = NULL;
    964	        float v = 0;
    965	
    966	        color_skip_seps(&p);
    967	        if (!*p || *p == ')')
    968	            break;
    969	        v = (float)strtod(p, &end);
    970	        if (end == p)
    971	            break;
    972	        if (*end == '%') {
    973	            pct[idx] = 1;
    974	            if (idx == 3)
    975	                v /= 100.0f;
    976	            else
    977	                v = v * 255.0f / 100.0f;
    978	            end++;
    979	        }
    980	        comp[idx++] = v;
    981	        p = end;
    982	    }
  ```

- **L1087–1103** · `while` · 17 行 · 嵌套0 · 函数 `color_read_hsl_components`

  ```c
   1087	    while (*p && *p != ')' && idx < 4) {
   1088	        char *end = NULL;
   1089	        float v = 0;
   1090	
   1091	        color_skip_seps(&p);
   1092	        if (!*p || *p == ')')
   1093	            break;
   1094	        v = (float)strtod(p, &end);
   1095	        if (end == p)
   1096	            break;
   1097	        if (*end == '%') {
   1098	            v /= 100.0f;
   1099	            end++;
   1100	        }
   1101	        comp[idx++] = v;
   1102	        p = end;
   1103	    }
  ```

- **L1163–1173** · `for` · 11 行 · 嵌套0 · 函数 `color_parse_named`

  ```c
   1163	    for (i = 0; i < sizeof(g_named_colors) / sizeof(g_named_colors[0]); i++) {
   1164	        if (strlen(g_named_colors[i].name) == len &&
   1165	            hpe_str_ieq_n(s, g_named_colors[i].name, len)) {
   1166	            uint32_t rgb = g_named_colors[i].rgb;
   1167	            out->r = (uint8_t)((rgb >> 16) & 0xFF);
   1168	            out->g = (uint8_t)((rgb >> 8) & 0xFF);
   1169	            out->b = (uint8_t)(rgb & 0xFF);
   1170	            out->a = g_named_colors[i].a;
   1171	            return 1;
   1172	        }
   1173	    }
  ```

- **L1193–1194** · `while` · 2 行 · 嵌套0 · 函数 `hpe_color_parse`

  ```c
   1193	    while (*s && hpe_is_space(*s))
   1194	        s++;
  ```

- **L1196–1197** · `while` · 2 行 · 嵌套0 · 函数 `hpe_color_parse`

  ```c
   1196	    while (len > 0 && hpe_is_space(s[len - 1]))
   1197	        len--;
  ```

- **L1234–1236** · `for` · 3 行 · 嵌套0 · 函数 `hpe_event_is_pointer_like`

  ```c
   1234	    for (i = 0; names[i]; i++)
   1235	        if (!strcmp(type, names[i]))
   1236	            return 1;
  ```

- **L1271–1273** · `for` · 3 行 · 嵌套0 · 函数 `hpe_is_legacy_octal`

  ```c
   1271	    for (i = 1; i < len; i++)
   1272	        if (s[i] < '0' || s[i] > '9')
   1273	            return 0;
  ```

- **L1293–1295** · `for` · 3 行 · 嵌套0 · 函数 `hpe_is_strict_reserved`

  ```c
   1293	    for (i = 0; words[i]; i++)
   1294	        if (!strcmp(name, words[i]))
   1295	            return 1;
  ```


### platform 平台层（9 个）

#### `src/platform/win32/hpe_win32.c`（9 个）

- **L399–413** · `for` · 15 行 · 嵌套0 · 函数 `hope_on_drop_files`

  ```c
    399	                for (i = 0; i < n; i++) {
    400	                    len = DragQueryFileW(drop, i, wpath, MAX_PATH);
    401	                    if (!len)
    402	                        continue;
    403	                    bytes = WideCharToMultiByte(CP_UTF8, 0, wpath, (int)len, utf8,
    404	                                                (int)sizeof(utf8), NULL, NULL);
    405	                    if (bytes <= 0 || bytes >= (int)sizeof(utf8))
    406	                        continue;
    407	                    utf8[bytes] = '\0';
    408	                    owned[count] = hpe_strdup(utf8);
    409	                    if (!owned[count])
    410	                        break;
    411	                    paths[count] = owned[count];
    412	                    count++;
    413	                }
  ```

- **L418–419** · `for` · 2 行 · 嵌套0 · 函数 `hope_on_drop_files`

  ```c
    418	                for (i = 0; i < (UINT)count; i++)
    419	                    hpe_free(owned[i]);
  ```

- **L731–734** · `while` · 4 行 · 嵌套0 · 函数 `hpe_window_run`

  ```c
    731	    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
    732	        TranslateMessage(&msg);
    733	        DispatchMessageW(&msg);
    734	    }
  ```

- **L1116–1119** · `for` · 4 行 · 嵌套0 · 函数 `hpe_path_dir`

  ```c
   1116	    for (i = 0; path[i]; i++) {
   1117	        if (path[i] == '/' || path[i] == '\\')
   1118	            last = i;
   1119	    }
  ```

- **L1165–1166** · `while` · 2 行 · 嵌套0 · 函数 `hpe_path_join`

  ```c
   1165	    while (rel && rel[0] == '.' && (rel[1] == '/' || rel[1] == '\\'))
   1166	        rel += 2;
  ```

- **L1200–1202** · `for` · 3 行 · 嵌套0 · 函数 `hpe_path_absolute`

  ```c
   1200	        for (i = 0; full[i]; i++)
   1201	            if (full[i] == '\\')
   1202	                full[i] = '/'; /* consistent separators in the address bar */
  ```

- **L1694–1700** · `for` · 7 行 · 嵌套0 · 函数 `mask_coverage`

  ```c
   1694	    for (i = 0; i < count; i++) {
   1695	        const unsigned char *px = (const unsigned char *)bits + (size_t)i * 4;
   1696	        unsigned char v = px[0] > px[1] ? px[0] : px[1];
   1697	        if (px[2] > v)
   1698	            v = px[2];
   1699	        cov[i] = v;
   1700	    }
  ```

- **L1875–1876** · `for` · 2 行 · 嵌套0 · 函数 `hpe_plat_emoji_glyph`

  ```c
   1875	        for (y = 0; y < gm.gmBlackBoxY; y++)
   1876	            for (x = 0; x < gm.gmBlackBoxX; x++)
  ```

- **L1876–1877** · `for` · 2 行 · 嵌套0 · 函数 `hpe_plat_emoji_glyph`

  ```c
   1876	            for (x = 0; x < gm.gmBlackBoxX; x++)
   1877	                cov[y * gm.gmBlackBoxX + x] = (unsigned char)(buf[y * stride + x] * 255 / 64);
  ```


### render 光栅/位图/字体（173 个）

#### `src/render/hpe_emoji.c`（18 个）

- **L125–130** · `while` · 6 行 · 嵌套0 · 函数 `hpe_emoji_seq_len`

  ```c
    125	    while (p < end) {
    126	        n = hpe_utf8_next(p, &cp);
    127	        if (n <= 0 || !is_modifier(cp))
    128	            break;
    129	        p += n;
    130	    }
  ```

- **L221–227** · `for` · 7 行 · 嵌套0 · 函数 `ttf_table`

  ```c
    221	    for (i = 0; i < num && i < 64; i++) {
    222	        size_t rec = 12 + (size_t)i * 16;
    223	        if (rec + 16 > f->len)
    224	            break;
    225	        if (memcmp(f->data + rec, tag, 4) == 0)
    226	            return rd32(f->data, f->len, rec + 8);
    227	    }
  ```

- **L245–265** · `for` · 21 行 · 嵌套0 · 函数 `cmap_pick`

  ```c
    245	    for (i = 0; i < n && i < 32; i++) {
    246	        size_t rec = cmap + 4 + (size_t)i * 8;
    247	        uint32_t plat = rd16(f->data, f->len, rec);
    248	        uint32_t enc = rd16(f->data, f->len, rec + 2);
    249	        uint32_t off = rd32(f->data, f->len, rec + 4);
    250	        uint32_t fmt = rd16(f->data, f->len, cmap + off);
    251	        uint32_t score = 0;
    252	        if (fmt == 12 && plat == 3 && enc == 10)
    253	            score = 4;
    254	        else if (fmt == 12)
    255	            score = 3;
    256	        else if (fmt == 4 && ((plat == 3 && enc == 1) || plat == 0))
    257	            score = 2;
    258	        else if (fmt == 4)
    259	            score = 1;
    260	        if (score > best_score) {
    261	            best_score = score;
    262	            f->cmap_sub = cmap + off;
    263	            f->cmap_fmt = (int)fmt;
    264	        }
    265	    }
  ```

- **L359–368** · `while` · 10 行 · 嵌套0 · 函数 `cmap_lookup`

  ```c
    359	        while (lo < hi) {
    360	            uint32_t mid = (lo + hi) / 2, rec = sub + 16 + (size_t)mid * 12;
    361	            uint32_t s = rd32(f->data, f->len, rec), e = rd32(f->data, f->len, rec + 4);
    362	            if (cp < s)
    363	                hi = mid;
    364	            else if (cp > e)
    365	                lo = mid + 1;
    366	            else
    367	                return rd32(f->data, f->len, rec + 8) + (cp - s);
    368	        }
  ```

- **L374–389** · `for` · 16 行 · 嵌套0 · 函数 `cmap_lookup`

  ```c
    374	        for (i = 0; i < segs && i < 8192; i++) {
    375	            uint32_t end = rd16(f->data, f->len, ends + (size_t)i * 2);
    376	            uint32_t start = rd16(f->data, f->len, ends + ((size_t)segs + 1) * 2 + (size_t)i * 2);
    377	            uint32_t delta = rd16(f->data, f->len, ends + (size_t)segs * 2 + 2 + (size_t)i * 2);
    378	            uint32_t ro = rd16(f->data, f->len, ends + (size_t)segs * 4 + 2 + (size_t)i * 2);
    379	            if (cp >= start && cp <= end) {
    380	                if (ro == 0)
    381	                    return (int)((cp + delta) & 0xFFFFu);
    382	                {
    383	                    size_t gi = ends + (size_t)segs * 4 + 2 + (size_t)i * 2 + ro +
    384	                                (size_t)(cp - start) * 2;
    385	                    uint32_t g = rd16(f->data, f->len, gi);
    386	                    return g == 0 ? 0 : (uint32_t)((int)(g + delta) & 0xFFFFu);
    387	                }
    388	            }
    389	        }
  ```

- **L410–422** · `while` · 13 行 · 嵌套0 · 函数 `colr_lookup`

  ```c
    410	    while (lo < hi) {
    411	        uint32_t mid = (lo + hi) / 2, rec = f->base_off + (size_t)mid * 6;
    412	        uint32_t g = rd16(f->data, f->len, rec);
    413	        if (g < gid)
    414	            lo = mid + 1;
    415	        else if (g > gid)
    416	            hi = mid;
    417	        else {
    418	            *out_first = rd16(f->data, f->len, rec + 2);
    419	            *out_count = rd16(f->data, f->len, rec + 4);
    420	            return *out_count > 0;
    421	        }
    422	    }
  ```

- **L465–468** · `for` · 4 行 · 嵌套0 · 函数 `emoji_font_for`

  ```c
    465	    for (i = 0; i < g_font_count; i++) {
    466	        if ((int)(g_fonts[i].px + 0.5f) == px)
    467	            return g_fonts[i].font;
    468	    }
  ```

- **L498–501** · `for` · 4 行 · 嵌套0 · 函数 `sprite_key`

  ```c
    498	    for (i = 0; i < len; i++) {
    499	        h ^= (unsigned char)seq[i];
    500	        h *= 1099511628211ULL;
    501	    }
  ```

- **L522–532** · `for` · 11 行 · 嵌套0 · 函数 `sprite_slot`

  ```c
    522	    for (i = 0; i < HPE_EMOJI_SPRITE_MAX; i++) {
    523	        HpeSpriteEntry *e = &g_sprites[(idx + i) & (HPE_EMOJI_SPRITE_MAX - 1)];
    524	        if (e->key == 0) {
    525	            *out_empty = e;
    526	            return;
    527	        }
    528	        if (e->key == key) {
    529	            *out_hit = e;
    530	            return;
    531	        }
    532	    }
  ```

- **L543–551** · `for` · 9 行 · 嵌套0 · 函数 `sprite_flush`

  ```c
    543	    for (i = 0; i < HPE_EMOJI_SPRITE_MAX; i++) {
    544	        if (g_sprites[i].key) {
    545	            if (getenv("HPE_TRACE_EMOJI"))
    546	                fprintf(stderr, "sprite flush: free %p (%dx%d)\n", (void *)g_sprites[i].sp.pixels,
    547	                        g_sprites[i].sp.w, g_sprites[i].sp.h);
    548	            hpe_free(g_sprites[i].sp.pixels);
    549	            g_sprites[i].key = 0;
    550	        }
    551	    }
  ```

- **L562–565** · `for` · 4 行 · 嵌套0 · 函数 `sprite_occupied`

  ```c
    562	    for (i = 0; i < HPE_EMOJI_SPRITE_MAX; i++) {
    563	        if (g_sprites[i].key)
    564	            n++;
    565	    }
  ```

- **L591–609** · `for` · 19 行 · 嵌套0 · 函数 `sprite_bbox`

  ```c
    591	    for (i = 0; i < count; i++) {
    592	        uint32_t gid = rd16(g_file.data, g_file.len, g_file.layer_off + (size_t)(first + i) * 4);
    593	        HpeGlyphOutline ol = {0};
    594	        if (gid == 0 || !hpe_plat_emoji_glyph(font, gid, &ol))
    595	            continue;
    596	        if (!any) {
    597	            left = ol.left;
    598	            right = ol.left + ol.w;
    599	            top = ol.baseline;
    600	            bottom = ol.h - ol.baseline;
    601	            any = 1;
    602	        } else {
    603	            left = HPE_MIN(left, ol.left);
    604	            right = HPE_MAX(right, ol.left + ol.w);
    605	            top = HPE_MAX(top, ol.baseline);
    606	            bottom = HPE_MAX(bottom, ol.h - ol.baseline);
    607	        }
    608	        hpe_free(ol.coverage);
    609	    }
  ```

- **L634–656** · `for` · 23 行 · 嵌套0 · 函数 `sprite_blend_layer`

  ```c
    634	    for (y = 0; y < ol->h; y++) {
    635	        int ty = dy + y;
    636	        if (ty < 0 || ty >= h)
    637	            continue;
    638	        for (x = 0; x < ol->w; x++) {
    639	            int tx = dx + x;
    640	            uint32_t *dst = NULL;
    641	            float sa = 0, da = 0, oa = 0, r = 0, g = 0, b = 0;
    642	            if (tx < 0 || tx >= w)
    643	                continue;
    644	            dst = &pixels[(size_t)ty * w + tx];
    645	            sa = (ol->coverage[(size_t)y * ol->w + x] / 255.0f) * (color.a / 255.0f);
    646	            da = ((*dst >> 24) & 0xFF) / 255.0f;
    647	            oa = sa + da * (1.0f - sa);
    648	            if (oa <= 0.0f)
    649	                continue;
    650	            r = (color.r / 255.0f * sa + ((*dst >> 16) & 0xFF) / 255.0f * da * (1.0f - sa)) / oa;
    651	            g = (color.g / 255.0f * sa + ((*dst >> 8) & 0xFF) / 255.0f * da * (1.0f - sa)) / oa;
    652	            b = (color.b / 255.0f * sa + (*dst & 0xFF) / 255.0f * da * (1.0f - sa)) / oa;
    653	            *dst = ((uint32_t)(oa * 255.0f + 0.5f) << 24) | ((uint32_t)(r * 255.0f + 0.5f) << 16) |
    654	                   ((uint32_t)(g * 255.0f + 0.5f) << 8) | (uint32_t)(b * 255.0f + 0.5f);
    655	        }
    656	    }
  ```

- **L638–655** · `for` · 18 行 · 嵌套1 · 函数 `sprite_blend_layer`

  ```c
    638	        for (x = 0; x < ol->w; x++) {
    639	            int tx = dx + x;
    640	            uint32_t *dst = NULL;
    641	            float sa = 0, da = 0, oa = 0, r = 0, g = 0, b = 0;
    642	            if (tx < 0 || tx >= w)
    643	                continue;
    644	            dst = &pixels[(size_t)ty * w + tx];
    645	            sa = (ol->coverage[(size_t)y * ol->w + x] / 255.0f) * (color.a / 255.0f);
    646	            da = ((*dst >> 24) & 0xFF) / 255.0f;
    647	            oa = sa + da * (1.0f - sa);
    648	            if (oa <= 0.0f)
    649	                continue;
    650	            r = (color.r / 255.0f * sa + ((*dst >> 16) & 0xFF) / 255.0f * da * (1.0f - sa)) / oa;
    651	            g = (color.g / 255.0f * sa + ((*dst >> 8) & 0xFF) / 255.0f * da * (1.0f - sa)) / oa;
    652	            b = (color.b / 255.0f * sa + (*dst & 0xFF) / 255.0f * da * (1.0f - sa)) / oa;
    653	            *dst = ((uint32_t)(oa * 255.0f + 0.5f) << 24) | ((uint32_t)(r * 255.0f + 0.5f) << 16) |
    654	                   ((uint32_t)(g * 255.0f + 0.5f) << 8) | (uint32_t)(b * 255.0f + 0.5f);
    655	        }
  ```

- **L683–693** · `for` · 11 行 · 嵌套0 · 函数 `sprite_layers_composite`

  ```c
    683	    for (i = 0; i < count; i++) {
    684	        uint32_t lg = rd16(g_file.data, g_file.len, g_file.layer_off + (size_t)(first + i) * 4);
    685	        uint32_t pi = rd16(g_file.data, g_file.len, g_file.layer_off + (size_t)(first + i) * 4 + 2);
    686	        HpeGlyphOutline ol = {0};
    687	        if (lg == 0 || !hpe_plat_emoji_glyph(font, lg, &ol))
    688	            continue;
    689	        sprite_blend_layer(pixels, w, h, &ol, ol.left - left, top - ol.baseline,
    690	                           cpal_color(&g_file, pi, fg));
    691	        hpe_free(ol.coverage);
    692	        any = 1;
    693	    }
  ```

- **L819–845** · `for` · 27 行 · 嵌套0 · 函数 `hpe_emoji_blit`

  ```c
    819	    for (sy = 0; sy < sp->h; sy++) {
    820	        int ty = y + sy;
    821	        uint32_t *dstrow = NULL;
    822	        if (ty < 0 || ty >= pm->height || ty < pm->clip_y0 || ty >= pm->clip_y1)
    823	            continue;
    824	        dstrow = pm->pixels + (size_t)ty * (size_t)(pm->stride / 4);
    825	        for (sx = 0; sx < sp->w; sx++) {
    826	            int tx = x + sx;
    827	            uint32_t s = sp->pixels[(size_t)sy * sp->w + sx], d;
    828	            uint32_t sa = 0, inv = 0, sr = 0, sg = 0, sb = 0, dr = 0, dg = 0, db = 0;
    829	            if (tx < 0 || tx >= pm->width || tx < pm->clip_x0 || tx >= pm->clip_x1)
    830	                continue;
    831	            sa = (s >> 24) & 0xFFu;
    832	            if (sa == 0)
    833	                continue;
    834	            d = dstrow[tx];
    835	            sr = (s >> 16) & 0xFFu;
    836	            sg = (s >> 8) & 0xFFu;
    837	            sb = s & 0xFFu;
    838	            dr = (d >> 16) & 0xFFu;
    839	            dg = (d >> 8) & 0xFFu;
    840	            db = d & 0xFFu;
    841	            inv = 255u - sa;
    842	            dstrow[tx] = 0xFF000000u | (((sr * sa + dr * inv) / 255u) << 16) |
    843	                         (((sg * sa + dg * inv) / 255u) << 8) | ((sb * sa + db * inv) / 255u);
    844	        }
    845	    }
  ```

- **L825–844** · `for` · 20 行 · 嵌套1 · 函数 `hpe_emoji_blit`

  ```c
    825	        for (sx = 0; sx < sp->w; sx++) {
    826	            int tx = x + sx;
    827	            uint32_t s = sp->pixels[(size_t)sy * sp->w + sx], d;
    828	            uint32_t sa = 0, inv = 0, sr = 0, sg = 0, sb = 0, dr = 0, dg = 0, db = 0;
    829	            if (tx < 0 || tx >= pm->width || tx < pm->clip_x0 || tx >= pm->clip_x1)
    830	                continue;
    831	            sa = (s >> 24) & 0xFFu;
    832	            if (sa == 0)
    833	                continue;
    834	            d = dstrow[tx];
    835	            sr = (s >> 16) & 0xFFu;
    836	            sg = (s >> 8) & 0xFFu;
    837	            sb = s & 0xFFu;
    838	            dr = (d >> 16) & 0xFFu;
    839	            dg = (d >> 8) & 0xFFu;
    840	            db = d & 0xFFu;
    841	            inv = 255u - sa;
    842	            dstrow[tx] = 0xFF000000u | (((sr * sa + dr * inv) / 255u) << 16) |
    843	                         (((sg * sa + dg * inv) / 255u) << 8) | ((sb * sa + db * inv) / 255u);
    844	        }
  ```

- **L861–864** · `for` · 4 行 · 嵌套0 · 函数 `hpe_emoji_shutdown`

  ```c
    861	    for (i = 0; i < g_font_count; i++) {
    862	        hpe_plat_emoji_font_destroy(g_fonts[i].font);
    863	        g_fonts[i].font = NULL;
    864	    }
  ```

#### `src/render/hpe_font.c`（19 个）

- **L97–100** · `for` · 4 行 · 嵌套0 · 函数 `adv_slot`

  ```c
     97	        for (i = 0; i < font->adv_size; i++) {
     98	            font->adv[i].codepoint = 0xFFFFFFFFu;
     99	            font->adv[i].advance = 0.0f;
    100	        }
  ```

- **L104–110** · `for` · 7 行 · 嵌套0 · 函数 `adv_slot`

  ```c
    104	    for (i = 0; i < font->adv_size; i++) {
    105	        HpeAdvEntry *e = &font->adv[(idx + i) & mask];
    106	        if (e->codepoint == cp)
    107	            return e;
    108	        if (e->codepoint == 0xFFFFFFFFu)
    109	            return create ? e : NULL;
    110	    }
  ```

- **L145–149** · `for` · 5 行 · 嵌套0 · 函数 `hpe_font_get`

  ```c
    145	    for (i = 0; i < g_font_count; i++) {
    146	        if ((int)(g_fonts[i]->size + 0.5f) == px && g_fonts[i]->weight == weight &&
    147	            g_fonts[i]->family == family)
    148	            return g_fonts[i];
    149	    }
  ```

- **L244–245** · `for` · 2 行 · 嵌套0 · 函数 `cov_slot`

  ```c
    244	        for (i = 0; i < HPE_COV_CACHE_SIZE; i++)
    245	            font->cov[i].codepoint = 0xFFFFFFFFu;
  ```

- **L249–255** · `for` · 7 行 · 嵌套0 · 函数 `cov_slot`

  ```c
    249	    for (i = 0; i < HPE_COV_CACHE_SIZE; i++) {
    250	        HpeCovEntry *e = &font->cov[(idx + i) & mask];
    251	        if (e->codepoint == cp)
    252	            return e;
    253	        if (e->codepoint == 0xFFFFFFFFu)
    254	            return create ? e : NULL;
    255	    }
  ```

- **L300–317** · `for` · 18 行 · 嵌套0 · 函数 `hpe_font_resolve`

  ```c
    300	    for (i = 0; i < HPE_FONT_FB_MAX; i++) {
    301	        if (!font->fb[i]) {
    302	            font->fb[i] = (HpeFont *)hpe_calloc(1, sizeof(HpeFont));
    303	            font->fb[i]->plat = hpe_plat_font_create_face(font->size, font->weight,
    304	                                                          k_fb_names[i]);
    305	            font->fb[i]->size = font->size;
    306	            font->fb[i]->weight = font->weight;
    307	            font->fb[i]->family = font->family;
    308	            font->fb[i]->is_fb = 1;
    309	            if (!font->fb[i]->plat) {
    310	                hpe_free(font->fb[i]);
    311	                font->fb[i] = NULL;
    312	                continue;
    313	            }
    314	        }
    315	        if (font_covers(font->fb[i], codepoint))
    316	            return font->fb[i];
    317	    }
  ```

- **L377–386** · `while` · 10 行 · 嵌套0 · 函数 `hpe_font_measure`

  ```c
    377	    while (p < end) {
    378	        uint32_t cp = 0;
    379	        int n = hpe_utf8_next(p, &cp);
    380	        if (n <= 0)
    381	            break;
    382	        p += n;
    383	        if (cp == '\n' || cp == '\r')
    384	            continue;
    385	        w += hpe_font_advance(font, cp);
    386	    }
  ```

- **L402–405** · `for` · 4 行 · 嵌套0 · 函数 `mask_hash`

  ```c
    402	    for (i = 0; i < len; i++) {
    403	        h ^= (unsigned char)text[i];
    404	        h *= 1099511628211ULL;
    405	    }
  ```

- **L430–440** · `for` · 11 行 · 嵌套0 · 函数 `mask_slot`

  ```c
    430	    for (i = 0; i < HPE_MASK_CACHE_SIZE; i++) {
    431	        HpeMaskEntry *e = &font->masks[(idx + i) & mask];
    432	        if (e->key == 0) {
    433	            *out_empty = e;
    434	            return;
    435	        }
    436	        if (e->key == key) {
    437	            *out_hit = e;
    438	            return;
    439	        }
    440	    }
  ```

- **L455–460** · `for` · 6 行 · 嵌套0 · 函数 `mask_flush`

  ```c
    455	    for (i = 0; i < HPE_MASK_CACHE_SIZE; i++) {
    456	        if (font->masks[i].key) {
    457	            hpe_text_mask_free(&font->masks[i].mask);
    458	            font->masks[i].key = 0;
    459	        }
    460	    }
  ```

- **L503–514** · `while` · 12 行 · 嵌套0 · 函数 `run_is_simple`

  ```c
    503	    while (p < end) {
    504	        uint32_t cp = 0;
    505	        int n = 0;
    506	        if (hpe_emoji_seq_len(p, (int)(end - p)) > 0)
    507	            return 0;
    508	        n = hpe_utf8_next(p, &cp);
    509	        if (n <= 0)
    510	            return 0;
    511	        if (hpe_font_resolve(font, cp) != font)
    512	            return 0;
    513	        p += n;
    514	    }
  ```

- **L545–584** · `while` · 40 行 · 嵌套0 · 函数 `segments_build` ⚠ 长体40行

  ```c
    545	    while (p < end && n_segs < max) {
    546	        int el = hpe_emoji_seq_len(p, (int)(end - p));
    547	        if (el > 0) {
    548	            const char *q = p + el;
    549	            segs[n_segs].text = p;
    550	            segs[n_segs].len = el;
    551	            segs[n_segs].font = NULL;
    552	            segs[n_segs].adv_start = acc;
    553	            n_segs++;
    554	            while (p < q) {
    555	                uint32_t cp = 0;
    556	                int n = hpe_utf8_next(p, &cp);
    557	                if (n <= 0)
    558	                    break;
    559	                acc += hpe_font_advance(font, cp);
    560	                p += n;
    561	            }
    562	            continue;
    563	        }
    564	        {
    565	            uint32_t cp;
    566	            int n = hpe_utf8_next(p, &cp);
    567	            HpeFont *src;
    568	            if (n <= 0)
    569	                break;
    570	            src = hpe_font_resolve(font, cp);
    571	            if (n_segs > 0 && segs[n_segs - 1].font == src &&
    572	                segs[n_segs - 1].text + segs[n_segs - 1].len == p) {
    573	                segs[n_segs - 1].len += n;
    574	            } else {
    575	                segs[n_segs].text = p;
    576	                segs[n_segs].len = n;
    577	                segs[n_segs].font = src;
    578	                segs[n_segs].adv_start = acc;
    579	                n_segs++;
    580	            }
    581	            acc += hpe_font_advance(font, cp);
    582	            p += n;
    583	        }
    584	    }
  ```

- **L554–561** · `while` · 8 行 · 嵌套1 · 函数 `segments_build`

  ```c
    554	            while (p < q) {
    555	                uint32_t cp = 0;
    556	                int n = hpe_utf8_next(p, &cp);
    557	                if (n <= 0)
    558	                    break;
    559	                acc += hpe_font_advance(font, cp);
    560	                p += n;
    561	            }
  ```

- **L602–615** · `for` · 14 行 · 嵌套0 · 函数 `mask_blit`

  ```c
    602	    for (y = 0; y < m->height; y++) {
    603	        int ty = dy0 + y;
    604	        if (ty < 0 || ty >= dh)
    605	            continue;
    606	        for (x = 0; x < m->width; x++) {
    607	            int tx = dx0 + x;
    608	            unsigned char v = 0;
    609	            if (tx < 0 || tx >= dw)
    610	                continue;
    611	            v = m->coverage[(size_t)y * m->width + x];
    612	            if (dst[(size_t)ty * dw + tx] < v)
    613	                dst[(size_t)ty * dw + tx] = v;
    614	        }
    615	    }
  ```

- **L606–614** · `for` · 9 行 · 嵌套1 · 函数 `mask_blit`

  ```c
    606	        for (x = 0; x < m->width; x++) {
    607	            int tx = dx0 + x;
    608	            unsigned char v = 0;
    609	            if (tx < 0 || tx >= dw)
    610	                continue;
    611	            v = m->coverage[(size_t)y * m->width + x];
    612	            if (dst[(size_t)ty * dw + tx] < v)
    613	                dst[(size_t)ty * dw + tx] = v;
    614	        }
  ```

- **L645–649** · `for` · 5 行 · 嵌套0 · 函数 `mask_compose`

  ```c
    645	    for (i = 0; i < n; i++) {
    646	        HpeFont *f = segs[i].font ? segs[i].font : font;
    647	        max_asc = HPE_MAX(max_asc, hpe_plat_font_ascent(f->plat));
    648	        max_desc = HPE_MAX(max_desc, hpe_plat_font_descent(f->plat));
    649	    }
  ```

- **L658–666** · `for` · 9 行 · 嵌套0 · 函数 `mask_compose`

  ```c
    658	    for (i = 0; i < n; i++) {
    659	        HpeTextMask m = {0};
    660	        if (!segs[i].font)
    661	            continue;
    662	        if (hpe_plat_font_mask(segs[i].font->plat, segs[i].text, segs[i].len, dx, &m)) {
    663	            mask_blit(cov, w, h, (int)(segs[i].adv_start + 0.5f), dest_baseline - m.baseline, &m);
    664	            hpe_text_mask_free(&m);
    665	        }
    666	    }
  ```

- **L815–820** · `for` · 6 行 · 嵌套0 · 函数 `font_destroy`

  ```c
    815	    for (i = 0; i < HPE_FONT_FB_MAX; i++) {
    816	        if (f->fb[i]) {
    817	            font_destroy(f->fb[i]);
    818	            f->fb[i] = NULL;
    819	        }
    820	    }
  ```

- **L848–851** · `for` · 4 行 · 嵌套0 · 函数 `hpe_font_shutdown`

  ```c
    848	    for (i = 0; i < g_font_count; i++) {
    849	        font_destroy(g_fonts[i]);
    850	        g_fonts[i] = NULL;
    851	    }
  ```

#### `src/render/hpe_image.c`（117 个）

- **L204–205** · `while` · 2 行 · 嵌套0 · 函数 `mask_extract`

  ```c
    204	    while (shift < 32 && !((mask >> shift) & 1u))
    205	        shift++;
  ```

- **L206–207** · `while` · 2 行 · 嵌套0 · 函数 `mask_extract`

  ```c
    206	    while (bits < 32 && ((mask >> (shift + bits)) & 1u))
    207	        bits++;
  ```

- **L448–458** · `for` · 11 行 · 嵌套0 · 函数 `bmp_read_palette`

  ```c
    448	    for (i = 0; i < entries; i++) {
    449	        uint32_t b = br_u8(br), g = br_u8(br), r = br_u8(br);
    450	        if (br->error)
    451	            return -1;
    452	        palette[i][0] = (uint8_t)r;
    453	        palette[i][1] = (uint8_t)g;
    454	        palette[i][2] = (uint8_t)b;
    455	        palette[i][3] = 255;
    456	        if (entry_size == 4 && !br_skip(br, 1))
    457	            return -1;
    458	    }
  ```

- **L485–522** · `for` · 38 行 · 嵌套0 · 函数 `bmp_decode_row` ⚠ 长体38行

  ```c
    485	    for (i = 0; i < width; i++) {
    486	        int idx = 0, pi = 0;
    487	        uint32_t v = 0, a = 0;
    488	        switch (bpp) {
    489	        case 1:
    490	            idx = (row[i >> 3] >> (7 - (i & 7))) & 1;
    491	            pi = idx < palette_entries ? idx : 0;
    492	            dst[i] = pack_rgba(palette[pi][0], palette[pi][1], palette[pi][2], 255);
    493	            break;
    494	        case 4:
    495	            idx = (i & 1) ? (row[i >> 1] & 0x0F) : (row[i >> 1] >> 4);
    496	            pi = idx < palette_entries ? idx : 0;
    497	            dst[i] = pack_rgba(palette[pi][0], palette[pi][1], palette[pi][2], 255);
    498	            break;
    499	        case 8:
    500	            idx = row[i];
    501	            pi = idx < palette_entries ? idx : 0;
    502	            dst[i] = pack_rgba(palette[pi][0], palette[pi][1], palette[pi][2], 255);
    503	            break;
    504	        case 16:
    505	            v = (uint32_t)row[i * 2] | ((uint32_t)row[i * 2 + 1] << 8);
    506	            dst[i] = pack_rgba(mask_extract(v, rmask), mask_extract(v, gmask),
    507	                               mask_extract(v, bmask), 255);
    508	            break;
    509	        case 24:
    510	            dst[i] = pack_rgba(row[i * 3 + 2], row[i * 3 + 1], row[i * 3], 255);
    511	            break;
    512	        default: /* 32 */
    513	            v = (uint32_t)row[i * 4] | ((uint32_t)row[i * 4 + 1] << 8) |
    514	                ((uint32_t)row[i * 4 + 2] << 16) | ((uint32_t)row[i * 4 + 3] << 24);
    515	            a = amask ? mask_extract(v, amask) : 255u;
    516	            if (!amask && a == 0)
    517	                a = 255u;
    518	            dst[i] = pack_rgba(mask_extract(v, rmask), mask_extract(v, gmask),
    519	                               mask_extract(v, bmask), a);
    520	            break;
    521	        }
    522	    }
  ```

- **L574–581** · `for` · 8 行 · 嵌套0 · 函数 `bmp_decode_pixels`

  ```c
    574	    for (y = 0; y < hdr->height; y++) {
    575	        size_t src_row =
    576	            hdr->off_bits + (size_t)(hdr->top_down ? y : (hdr->height - 1 - y)) * row_pad;
    577	        const uint8_t *row = br->data + src_row;
    578	        uint32_t *dst = pixels + (size_t)y * (size_t)hdr->width;
    579	        bmp_decode_row(row, (int)hdr->width, hdr->bpp, palette, palette_entries, hdr->rmask,
    580	                       hdr->gmask, hdr->bmask, hdr->amask, dst);
    581	    }
  ```

- **L662–667** · `for` · 6 行 · 嵌套0 · 函数 `gif_lzw_reset`

  ```c
    662	    for (i = 0; i < n; i++) {
    663	        lzw->prefix[i] = 0xFFFF;
    664	        lzw->suffix[i] = (uint8_t)i;
    665	        lzw->first[i] = (uint8_t)i;
    666	        lzw->length[i] = 1;
    667	    }
  ```

- **L689–692** · `while` · 4 行 · 嵌套0 · 函数 `gif_bits`

  ```c
    689	    while (gb->bitcnt < code_size && gb->pos < gb->len) {
    690	        gb->bitbuf |= (uint32_t)gb->data[gb->pos++] << gb->bitcnt;
    691	        gb->bitcnt += 8;
    692	    }
  ```

- **L714–717** · `for` · 4 行 · 嵌套0 · 函数 `gif_lzw_walk`

  ```c
    714	    for (i = n - 1; i >= 0 && i < cap; i--) {
    715	        stack[i] = lzw->suffix[walk];
    716	        walk = lzw->prefix[walk];
    717	    }
  ```

- **L738–741** · `for` · 4 行 · 嵌套0 · 函数 `gif_lzw_emit`

  ```c
    738	    for (i = 0; i < sp; i++) {
    739	        if (written < out_cap)
    740	            out[written++] = stack[i];
    741	    }
  ```

- **L799–828** · `for` · 30 行 · 嵌套0 · 函数 `gif_lzw_decode` ⚠ 无界循环

  ```c
    799	    for (;;) {
    800	        uint32_t code = 0;
    801	        int sp = 0, first_byte = 0;
    802	        if (!gif_bits(&gb, lzw.code_size, &code))
    803	            break;
    804	        if ((int)code == lzw.clear_code) {
    805	            gif_lzw_reset(&lzw, min_code_size);
    806	            prev = -1;
    807	            continue;
    808	        }
    809	        if ((int)code == lzw.end_code)
    810	            break;
    811	        if ((int)code < lzw.next) {
    812	            /* the code names an existing entry: expand it into the stack */
    813	            sp = gif_lzw_walk(&lzw, (int)code, stack, cap);
    814	        } else {
    815	            /* the KwKwK case: the code names the entry being defined right now,
    816	             * i.e. the previous string followed by its own first byte */
    817	            if (prev < 0)
    818	                break;
    819	            sp = gif_lzw_walk(&lzw, prev, stack, cap);
    820	            if (sp >= cap)
    821	                break;
    822	            stack[sp++] = lzw.first[prev];
    823	        }
    824	        first_byte = stack[0];
    825	        written = gif_lzw_emit(out, out_cap, written, stack, sp);
    826	        gif_lzw_add(&lzw, prev, first_byte, sp);
    827	        prev = (int)code;
    828	    }
  ```

- **L869–878** · `for` · 10 行 · 嵌套0 · 函数 `gif_interlaced_row`

  ```c
    869	    for (p = 0; p < 4; p++) {
    870	        int start = k_gif_il_start[p], step = k_gif_il_step[p];
    871	        int count = gif_il_count(height, p);
    872	        if (row >= start && ((row - start) % step) == 0) {
    873	            int within = (row - start) / step;
    874	            if (within < count)
    875	                return offset + within;
    876	        }
    877	        offset += count;
    878	    }
  ```

- **L920–925** · `for` · 6 行 · 嵌套0 · 函数 `gif_read_header`

  ```c
    920	        for (i = 0; i < st->gct_entries; i++) {
    921	            st->gct[i][0] = (uint8_t)br_u8(br);
    922	            st->gct[i][1] = (uint8_t)br_u8(br);
    923	            st->gct[i][2] = (uint8_t)br_u8(br);
    924	            st->gct[i][3] = 255;
    925	        }
  ```

- **L952–957** · `for` · 6 行 · 嵌套0 · 函数 `gif_fill_background`

  ```c
    952	    for (i = 0; i < n; i++) {
    953	        canvas[i * 4 + 0] = cr;
    954	        canvas[i * 4 + 1] = cg;
    955	        canvas[i * 4 + 2] = cb;
    956	        canvas[i * 4 + 3] = 0;
    957	    }
  ```

- **L984–990** · `for` · 7 行 · 嵌套0 · 函数 `gif_handle_extension` ⚠ 无界循环

  ```c
    984	    for (;;) {
    985	        int sz = br_u8(br);
    986	        if (br->error || sz == 0)
    987	            break;
    988	        if (!br_skip(br, (size_t)sz))
    989	            break;
    990	    }
  ```

- **L1007–1027** · `for` · 21 行 · 嵌套0 · 函数 `gif_read_subblocks` ⚠ 无界循环

  ```c
   1007	    for (;;) {
   1008	        int sz = br_u8(br);
   1009	        if (br->error || sz == 0)
   1010	            break;
   1011	        if (!br_need(br, (size_t)sz))
   1012	            break;
   1013	        if (data_len + (size_t)sz > data_cap) {
   1014	            size_t ncap = data_cap ? data_cap : 4096;
   1015	            uint8_t *nb = NULL;
   1016	            while (ncap < data_len + (size_t)sz)
   1017	                ncap *= 2;
   1018	            nb = (uint8_t *)hpe_realloc(data, ncap);
   1019	            if (!nb)
   1020	                break;
   1021	            data = nb;
   1022	            data_cap = ncap;
   1023	        }
   1024	        memcpy(data + data_len, br->data + br->pos, (size_t)sz);
   1025	        br->pos += (size_t)sz;
   1026	        data_len += (size_t)sz;
   1027	    }
  ```

- **L1016–1017** · `while` · 2 行 · 嵌套1 · 函数 `gif_read_subblocks`

  ```c
   1016	            while (ncap < data_len + (size_t)sz)
   1017	                ncap *= 2;
  ```

- **L1052–1064** · `for` · 13 行 · 嵌套0 · 函数 `gif_paint_indices`

  ```c
   1052	    for (r = 0; r < ih; r++) {
   1053	        int src_row = interlaced ? gif_interlaced_row((int)r, (int)ih) : (int)r;
   1054	        for (col = 0; col < iw; col++) {
   1055	            uint32_t dx = ix + col, dy = iy + r;
   1056	            int idx = indices[(size_t)src_row * iw + col];
   1057	            if (idx < 0 || idx >= palette_entries)
   1058	                idx = 0;
   1059	            canvas[((size_t)dy * width + dx) * 4 + 0] = palette[idx][0];
   1060	            canvas[((size_t)dy * width + dx) * 4 + 1] = palette[idx][1];
   1061	            canvas[((size_t)dy * width + dx) * 4 + 2] = palette[idx][2];
   1062	            canvas[((size_t)dy * width + dx) * 4 + 3] = 255;
   1063	        }
   1064	    }
  ```

- **L1054–1063** · `for` · 10 行 · 嵌套1 · 函数 `gif_paint_indices`

  ```c
   1054	        for (col = 0; col < iw; col++) {
   1055	            uint32_t dx = ix + col, dy = iy + r;
   1056	            int idx = indices[(size_t)src_row * iw + col];
   1057	            if (idx < 0 || idx >= palette_entries)
   1058	                idx = 0;
   1059	            canvas[((size_t)dy * width + dx) * 4 + 0] = palette[idx][0];
   1060	            canvas[((size_t)dy * width + dx) * 4 + 1] = palette[idx][1];
   1061	            canvas[((size_t)dy * width + dx) * 4 + 2] = palette[idx][2];
   1062	            canvas[((size_t)dy * width + dx) * 4 + 3] = 255;
   1063	        }
  ```

- **L1093–1098** · `for` · 6 行 · 嵌套0 · 函数 `gif_render_frame`

  ```c
   1093	        for (i = 0; i < palette_entries; i++) {
   1094	            palette[i][0] = (uint8_t)br_u8(br);
   1095	            palette[i][1] = (uint8_t)br_u8(br);
   1096	            palette[i][2] = (uint8_t)br_u8(br);
   1097	            palette[i][3] = 255;
   1098	        }
  ```

- **L1136–1151** · `for` · 16 行 · 嵌套0 · 函数 `gif_scan_blocks` ⚠ 无界循环

  ```c
   1136	    for (;;) {
   1137	        int block = br_u8(br);
   1138	        if (br->error)
   1139	            break;
   1140	        if (block == 0x3B) /* trailer */
   1141	            break;
   1142	        if (block == 0x21) { /* extension */
   1143	            gif_handle_extension(br);
   1144	            if (br->error)
   1145	                break;
   1146	            continue;
   1147	        }
   1148	        if (block != 0x2C)
   1149	            break; /* not an image descriptor */
   1150	        return gif_render_frame(br, st, canvas);
   1151	    }
  ```

- **L1189–1191** · `for` · 3 行 · 嵌套0 · 函数 `decode_gif`

  ```c
   1189	    for (i = 0; i < n; i++)
   1190	        pixels[i] =
   1191	            pack_rgba(canvas[i * 4], canvas[i * 4 + 1], canvas[i * 4 + 2], canvas[i * 4 + 3]);
  ```

- **L1225–1226** · `for` · 2 行 · 嵌套0 · 函数 `huff_build`

  ```c
   1225	    for (i = 0; i < n; i++)
   1226	        t->count[lengths[i]]++;
  ```

- **L1231–1236** · `for` · 6 行 · 嵌套0 · 函数 `huff_build`

  ```c
   1231	    for (i = 1; i < 16; i++) {
   1232	        left <<= 1;
   1233	        left -= t->count[i];
   1234	        if (left < 0)
   1235	            return 0;
   1236	    }
  ```

- **L1238–1239** · `for` · 2 行 · 嵌套0 · 函数 `huff_build`

  ```c
   1238	    for (i = 1; i < 15; i++)
   1239	        offs[i + 1] = (uint16_t)(offs[i] + t->count[i]);
  ```

- **L1240–1243** · `for` · 4 行 · 嵌套0 · 函数 `huff_build`

  ```c
   1240	    for (i = 0; i < n; i++) {
   1241	        if (lengths[i])
   1242	            t->symbol[offs[lengths[i]]++] = (uint16_t)i;
   1243	    }
  ```

- **L1265–1273** · `while` · 9 行 · 嵌套0 · 函数 `inf_bits`

  ```c
   1265	    while (s->bitcnt < need) {
   1266	        int b = br_u8(s->br);
   1267	        if (s->br->error) {
   1268	            s->error = 1;
   1269	            return 0;
   1270	        }
   1271	        s->bitbuf |= (uint32_t)b << s->bitcnt;
   1272	        s->bitcnt += 8;
   1273	    }
  ```

- **L1291–1303** · `for` · 13 行 · 嵌套0 · 函数 `inf_decode`

  ```c
   1291	    for (len = 1; len < 16; len++) {
   1292	        int b = inf_bits(s, 1);
   1293	        int count = 0;
   1294	        if (s->error)
   1295	            return -1;
   1296	        code |= b;
   1297	        count = t->count[len];
   1298	        if (code - first < count)
   1299	            return t->symbol[index + (code - first)];
   1300	        index += count;
   1301	        first = (first + count) << 1;
   1302	        code <<= 1;
   1303	    }
  ```

- **L1352–1355** · `for` · 4 行 · 嵌套0 · 函数 `outbuf_putn`

  ```c
   1352	    for (i = 0; i < n; i++) {
   1353	        if (!outbuf_put(o, src[i]))
   1354	            return 0;
   1355	    }
  ```

- **L1415–1419** · `for` · 5 行 · 嵌套0 · 函数 `inf_copy_match`

  ```c
   1415	    for (i = 0; i < length; i++) {
   1416	        uint8_t b = o->data[from + (size_t)i];
   1417	        if (!outbuf_put(o, b))
   1418	            return 0;
   1419	    }
  ```

- **L1435–1449** · `for` · 15 行 · 嵌套0 · 函数 `inf_codes` ⚠ 无界循环

  ```c
   1435	    for (;;) {
   1436	        int sym = inf_decode(s, lit);
   1437	        if (sym < 0) {
   1438	            s->error = 1;
   1439	            return 0;
   1440	        }
   1441	        if (sym < 256) {
   1442	            if (!outbuf_put(o, (uint8_t)sym))
   1443	                return 0;
   1444	        } else if (sym == 256) {
   1445	            return 1;
   1446	        } else if (!inf_copy_match(s, o, sym - 257, dist)) {
   1447	            return 0;
   1448	        }
   1449	    }
  ```

- **L1465–1466** · `for` · 2 行 · 嵌套0 · 函数 `inf_fixed`

  ```c
   1465	    for (i = 0; i < 144; i++)
   1466	        ll[i] = 8;
  ```

- **L1467–1468** · `for` · 2 行 · 嵌套0 · 函数 `inf_fixed`

  ```c
   1467	    for (; i < 256; i++)
   1468	        ll[i] = 9;
  ```

- **L1469–1470** · `for` · 2 行 · 嵌套0 · 函数 `inf_fixed`

  ```c
   1469	    for (; i < 280; i++)
   1470	        ll[i] = 7;
  ```

- **L1471–1472** · `for` · 2 行 · 嵌套0 · 函数 `inf_fixed`

  ```c
   1471	    for (; i < 288; i++)
   1472	        ll[i] = 8;
  ```

- **L1473–1474** · `for` · 2 行 · 嵌套0 · 函数 `inf_fixed`

  ```c
   1473	    for (i = 0; i < 30; i++)
   1474	        dl[i] = 5;
  ```

- **L1500–1505** · `for` · 6 行 · 嵌套0 · 函数 `inf_read_clen`

  ```c
   1500	    for (i = 0; i < hclen; i++) {
   1501	        int v = inf_bits(s, 3);
   1502	        if (s->error)
   1503	            return 0;
   1504	        clen[order[i]] = (uint8_t)v;
   1505	    }
  ```

- **L1541–1542** · `while` · 2 行 · 嵌套0 · 函数 `inf_apply_repeat`

  ```c
   1541	    while (repeat-- > 0 && *np < limit)
   1542	        lens[(*np)++] = (uint8_t)value;
  ```

- **L1564–1574** · `while` · 11 行 · 嵌套0 · 函数 `inf_read_lens`

  ```c
   1564	    while (n < hlit + hdist) {
   1565	        int sym = inf_decode(s, cl);
   1566	        if (sym < 0) {
   1567	            s->error = 1;
   1568	            return 0;
   1569	        }
   1570	        if (sym < 16)
   1571	            lens[n++] = (uint8_t)sym;
   1572	        else if (!inf_apply_repeat(s, sym, lens, &n, hlit + hdist))
   1573	            return 0;
   1574	    }
  ```

- **L1707–1717** · `do` · 11 行 · 嵌套0 · 函数 `zlib_inflate`

  ```c
   1707	    do {
   1708	        int type;
   1709	        final = inf_bits(&s, 1);
   1710	        if (s.error)
   1711	            return 0;
   1712	        type = inf_bits(&s, 2);
   1713	        if (s.error)
   1714	            return 0;
   1715	        if (!inf_one_block(&s, o, type))
   1716	            return 0;
   1717	    } while (!final);
  ```

- **L1717–1717** · `while` · 1 行 · 嵌套0 · 函数 `zlib_inflate`

  ```c
   1717	    } while (!final);
  ```

- **L1762–1763** · `for` · 2 行 · 嵌套0 · 函数 `png_unfilter_row`

  ```c
   1762	        for (i = bpp; i < rowbytes; i++)
   1763	            cur[i] = (uint8_t)(cur[i] + cur[i - bpp]);
  ```

- **L1767–1768** · `for` · 2 行 · 嵌套0 · 函数 `png_unfilter_row`

  ```c
   1767	            for (i = 0; i < rowbytes; i++)
   1768	                cur[i] = (uint8_t)(cur[i] + prev[i]);
  ```

- **L1772–1776** · `for` · 5 行 · 嵌套0 · 函数 `png_unfilter_row`

  ```c
   1772	        for (i = 0; i < rowbytes; i++) {
   1773	            int a = (i >= bpp) ? cur[i - bpp] : 0;
   1774	            int b = prev ? prev[i] : 0;
   1775	            cur[i] = (uint8_t)(cur[i] + ((a + b) >> 1));
   1776	        }
  ```

- **L1779–1784** · `for` · 6 行 · 嵌套0 · 函数 `png_unfilter_row`

  ```c
   1779	        for (i = 0; i < rowbytes; i++) {
   1780	            int a = (i >= bpp) ? cur[i - bpp] : 0;
   1781	            int b = prev ? prev[i] : 0;
   1782	            int c = (prev && i >= bpp) ? prev[i - bpp] : 0;
   1783	            cur[i] = (uint8_t)(cur[i] + paeth(a, b, c));
   1784	        }
  ```

- **L1849–1853** · `for` · 5 行 · 嵌套0 · 函数 `png_expand_gray`

  ```c
   1849	    for (x = 0; x < width; x++) {
   1850	        uint32_t v = png_gray_value(src, x, bit_depth);
   1851	        uint32_t a = (have_trns_gray && v == trns_gray) ? 0u : 255u;
   1852	        dst[x] = pack_rgba(v, v, v, a);
   1853	    }
  ```

- **L1870–1884** · `for` · 15 行 · 嵌套0 · 函数 `png_expand_truecolor`

  ```c
   1870	    for (x = 0; x < width; x++) {
   1871	        uint32_t r = 0, g = 0, b = 0, a = 255;
   1872	        if (bit_depth == 16) {
   1873	            r = src[x * 6];
   1874	            g = src[x * 6 + 2];
   1875	            b = src[x * 6 + 4];
   1876	        } else {
   1877	            r = src[x * 3];
   1878	            g = src[x * 3 + 1];
   1879	            b = src[x * 3 + 2];
   1880	        }
   1881	        if (have_trns_rgb && r == trns_rgb[0] && g == trns_rgb[1] && b == trns_rgb[2])
   1882	            a = 0;
   1883	        dst[x] = pack_rgba(r, g, b, a);
   1884	    }
  ```

- **L1904–1910** · `for` · 7 行 · 嵌套0 · 函数 `png_expand_palette`

  ```c
   1904	    for (x = 0; x < width; x++) {
   1905	        int idx = png_pal_index(src, x, bit_depth);
   1906	        if (idx >= palette_entries)
   1907	            idx = 0;
   1908	        dst[x] = pack_rgba(palette[idx * 3], palette[idx * 3 + 1], palette[idx * 3 + 2],
   1909	                           alpha ? alpha[idx] : 255);
   1910	    }
  ```

- **L1924–1934** · `for` · 11 行 · 嵌套0 · 函数 `png_expand_gray_alpha`

  ```c
   1924	    for (x = 0; x < width; x++) {
   1925	        uint32_t v = 0, a = 0;
   1926	        if (bit_depth == 16) {
   1927	            v = src[x * 4];
   1928	            a = src[x * 4 + 2];
   1929	        } else {
   1930	            v = src[x * 2];
   1931	            a = src[x * 2 + 1];
   1932	        }
   1933	        dst[x] = pack_rgba(v, v, v, a);
   1934	    }
  ```

- **L1948–1962** · `for` · 15 行 · 嵌套0 · 函数 `png_expand_rgba`

  ```c
   1948	    for (x = 0; x < width; x++) {
   1949	        uint32_t r = 0, g = 0, b = 0, a = 0;
   1950	        if (bit_depth == 16) {
   1951	            r = src[x * 8];
   1952	            g = src[x * 8 + 2];
   1953	            b = src[x * 8 + 4];
   1954	            a = src[x * 8 + 6];
   1955	        } else {
   1956	            r = src[x * 4];
   1957	            g = src[x * 4 + 1];
   1958	            b = src[x * 4 + 2];
   1959	            a = src[x * 4 + 3];
   1960	        }
   1961	        dst[x] = pack_rgba(r, g, b, a);
   1962	    }
  ```

- **L2141–2142** · `for` · 2 行 · 嵌套0 · 函数 `png_handle_trns`

  ```c
   2141	        for (i = 0; i < n; i++)
   2142	            pi->alpha[i] = br->data[chunk_start + i];
  ```

- **L2168–2195** · `for` · 28 行 · 嵌套0 · 函数 `png_read_chunks` ⚠ 无界循环

  ```c
   2168	    for (;;) {
   2169	        uint32_t clen = br_u32be(br);
   2170	        char type[5] = {0};
   2171	        size_t chunk_start = 0;
   2172	        int ok = 1;
   2173	        if (br->error)
   2174	            return 0;
   2175	        if (!br_bytes(br, type, 4) || !br_need(br, (size_t)clen + 4))
   2176	            return 0;
   2177	        type[4] = '\0';
   2178	        chunk_start = br->pos;
   2179	        if (memcmp(type, "IHDR", 4) == 0)
   2180	            ok = png_handle_ihdr(br, pi);
   2181	        else if (memcmp(type, "PLTE", 4) == 0)
   2182	            ok = png_handle_plte(br, pi, clen, chunk_start);
   2183	        else if (memcmp(type, "tRNS", 4) == 0)
   2184	            ok = png_handle_trns(br, pi, clen, chunk_start);
   2185	        else if (memcmp(type, "IDAT", 4) == 0)
   2186	            ok = outbuf_putn(&pi->idat, br->data + chunk_start, clen);
   2187	        else if (memcmp(type, "IEND", 4) == 0)
   2188	            return 1;
   2189	        if (!ok)
   2190	            return 0;
   2191	        /* every chunk ends with a 4-byte CRC, which we do not verify */
   2192	        br->pos = chunk_start + clen;
   2193	        if (br->error || !br_skip(br, 4))
   2194	            return 0;
   2195	    }
  ```

- **L2214–2222** · `for` · 9 行 · 嵌套0 · 函数 `png_expected_size`

  ```c
   2214	        for (p = 0; p < 7; p++) {
   2215	            int pw = ((int)pi->width - k_png_adam7_xs[p] + k_png_adam7_xd[p] - 1) /
   2216	                     k_png_adam7_xd[p];
   2217	            int ph = ((int)pi->height - k_png_adam7_ys[p] + k_png_adam7_yd[p] - 1) /
   2218	                     k_png_adam7_yd[p];
   2219	            if (pw > 0 && ph > 0)
   2220	                expected +=
   2221	                    (size_t)ph * (((size_t)pw * channels * pi->bit_depth + 7u) / 8u + 1u);
   2222	        }
  ```

- **L2247–2258** · `for` · 12 行 · 嵌套0 · 函数 `png_place_none`

  ```c
   2247	    for (y = 0; y < (int)pi->height; y++) {
   2248	        uint8_t *cur = NULL;
   2249	        if (off + raw_row1 + 1 > inflated->len)
   2250	            return 0;
   2251	        cur = raw + off + 1;
   2252	        png_unfilter_row(cur, prev, (int)raw_row1, bpp, raw[off]);
   2253	        png_expand_row(cur, (int)pi->width, pi->color_type, pi->bit_depth, pi->palette,
   2254	                       pi->palette_entries, pi->trns_gray, pi->have_trns_gray, pi->trns_rgb,
   2255	                       pi->have_trns_rgb, pi->alpha, pixels + (size_t)y * pi->width);
   2256	        prev = cur;
   2257	        off += raw_row1 + 1;
   2258	    }
  ```

- **L2283–2312** · `for` · 30 行 · 嵌套0 · 函数 `png_place_adam7`

  ```c
   2283	    for (p = 0; p < 7; p++) {
   2284	        int pw = ((int)pi->width - k_png_adam7_xs[p] + k_png_adam7_xd[p] - 1) / k_png_adam7_xd[p];
   2285	        int ph =
   2286	            ((int)pi->height - k_png_adam7_ys[p] + k_png_adam7_yd[p] - 1) / k_png_adam7_yd[p];
   2287	        int bpp = png_filter_bpp(pi->color_type, pi->bit_depth);
   2288	        size_t pass_row = ((size_t)pw * channels * pi->bit_depth + 7u) / 8u;
   2289	        uint8_t *prev = NULL;
   2290	        int py = 0;
   2291	        if (pw <= 0 || ph <= 0)
   2292	            continue;
   2293	        for (py = 0; py < ph; py++) {
   2294	            uint8_t *cur = NULL;
   2295	            int px = 0;
   2296	            if (off + pass_row + 1 > inflated->len)
   2297	                goto fail;
   2298	            cur = raw + off + 1;
   2299	            png_unfilter_row(cur, prev, (int)pass_row, bpp, raw[off]);
   2300	            png_expand_row(cur, pw, pi->color_type, pi->bit_depth, pi->palette,
   2301	                           pi->palette_entries, pi->trns_gray, pi->have_trns_gray, pi->trns_rgb,
   2302	                           pi->have_trns_rgb, pi->alpha, tmp);
   2303	            for (px = 0; px < pw; px++) {
   2304	                int dx = k_png_adam7_xs[p] + px * k_png_adam7_xd[p];
   2305	                int dy = k_png_adam7_ys[p] + py * k_png_adam7_yd[p];
   2306	                if (dx < (int)pi->width && dy < (int)pi->height)
   2307	                    pixels[(size_t)dy * pi->width + dx] = tmp[px];
   2308	            }
   2309	            prev = cur;
   2310	            off += pass_row + 1;
   2311	        }
   2312	    }
  ```

- **L2293–2311** · `for` · 19 行 · 嵌套1 · 函数 `png_place_adam7`

  ```c
   2293	        for (py = 0; py < ph; py++) {
   2294	            uint8_t *cur = NULL;
   2295	            int px = 0;
   2296	            if (off + pass_row + 1 > inflated->len)
   2297	                goto fail;
   2298	            cur = raw + off + 1;
   2299	            png_unfilter_row(cur, prev, (int)pass_row, bpp, raw[off]);
   2300	            png_expand_row(cur, pw, pi->color_type, pi->bit_depth, pi->palette,
   2301	                           pi->palette_entries, pi->trns_gray, pi->have_trns_gray, pi->trns_rgb,
   2302	                           pi->have_trns_rgb, pi->alpha, tmp);
   2303	            for (px = 0; px < pw; px++) {
   2304	                int dx = k_png_adam7_xs[p] + px * k_png_adam7_xd[p];
   2305	                int dy = k_png_adam7_ys[p] + py * k_png_adam7_yd[p];
   2306	                if (dx < (int)pi->width && dy < (int)pi->height)
   2307	                    pixels[(size_t)dy * pi->width + dx] = tmp[px];
   2308	            }
   2309	            prev = cur;
   2310	            off += pass_row + 1;
   2311	        }
  ```

- **L2303–2308** · `for` · 6 行 · 嵌套2 · 函数 `png_place_adam7` ⚠ 嵌套2层

  ```c
   2303	            for (px = 0; px < pw; px++) {
   2304	                int dx = k_png_adam7_xs[p] + px * k_png_adam7_xd[p];
   2305	                int dy = k_png_adam7_ys[p] + py * k_png_adam7_yd[p];
   2306	                if (dx < (int)pi->width && dy < (int)pi->height)
   2307	                    pixels[(size_t)dy * pi->width + dx] = tmp[px];
   2308	            }
  ```

- **L2415–2418** · `for` · 4 行 · 嵌套0 · 函数 `jpeg_huff_build`

  ```c
   2415	    for (i = 1; i <= 16; i++) {
   2416	        h->count[i] = counts[i];
   2417	        sum += counts[i];
   2418	    }
  ```

- **L2469–2498** · `while` · 30 行 · 嵌套0 · 函数 `jpeg_bits`

  ```c
   2469	    while (b->bitcnt < need) {
   2470	        int c = 0;
   2471	        if (b->eof)
   2472	            return -1;
   2473	        c = br_u8(&b->br);
   2474	        if (b->br.error) {
   2475	            b->eof = 1;
   2476	            return -1;
   2477	        }
   2478	        if (c == 0xFF) {
   2479	            int nxt = br_u8(&b->br);
   2480	            if (b->br.error) {
   2481	                b->eof = 1;
   2482	                return -1;
   2483	            }
   2484	            if (nxt == 0x00) {
   2485	                c = 0xFF; /* stuffed: a literal 0xFF in the entropy data */
   2486	            } else if (nxt == 0xFF) {
   2487	                b->br.pos -= 1; /* fill byte before the real marker */
   2488	                continue;
   2489	            } else {
   2490	                b->br.pos -= 2; /* leave the marker for the caller */
   2491	                b->marker = nxt;
   2492	                b->eof = 1;
   2493	                return -1;
   2494	            }
   2495	        }
   2496	        b->bitbuf |= (uint32_t)c << (24 - b->bitcnt);
   2497	        b->bitcnt += 8;
   2498	    }
  ```

- **L2516–2525** · `for` · 10 行 · 嵌套0 · 函数 `jpeg_huff_decode`

  ```c
   2516	    for (len = 1; len <= 16; len++) {
   2517	        int bit = jpeg_bits(b, 1);
   2518	        if (bit < 0)
   2519	            return -1;
   2520	        code = (code << 1) | bit;
   2521	        if (code - first < h->count[len])
   2522	            return h->value[index + (code - first)];
   2523	        index += h->count[len];
   2524	        first = (first + h->count[len]) << 1;
   2525	    }
  ```

- **L2587–2588** · `for` · 2 行 · 嵌套0 · 函数 `jpeg_idct`

  ```c
   2587	    for (i = 0; i < 64; i++)
   2588	        blk[i] = (float)(in[i] * (quant ? quant[i] : 1));
  ```

- **L2591–2598** · `for` · 8 行 · 嵌套0 · 函数 `jpeg_idct`

  ```c
   2591	    for (y = 0; y < 8; y++) {
   2592	        for (x = 0; x < 8; x++) {
   2593	            float s = 0.0f;
   2594	            for (k = 0; k < 8; k++)
   2595	                s += k_jpeg_idct_m[x][k] * blk[y * 8 + k];
   2596	            tmp[y * 8 + x] = s;
   2597	        }
   2598	    }
  ```

- **L2592–2597** · `for` · 6 行 · 嵌套1 · 函数 `jpeg_idct`

  ```c
   2592	        for (x = 0; x < 8; x++) {
   2593	            float s = 0.0f;
   2594	            for (k = 0; k < 8; k++)
   2595	                s += k_jpeg_idct_m[x][k] * blk[y * 8 + k];
   2596	            tmp[y * 8 + x] = s;
   2597	        }
  ```

- **L2594–2595** · `for` · 2 行 · 嵌套2 · 函数 `jpeg_idct` ⚠ 嵌套2层

  ```c
   2594	            for (k = 0; k < 8; k++)
   2595	                s += k_jpeg_idct_m[x][k] * blk[y * 8 + k];
  ```

- **L2600–2615** · `for` · 16 行 · 嵌套0 · 函数 `jpeg_idct`

  ```c
   2600	    for (x = 0; x < 8; x++) {
   2601	        for (y = 0; y < 8; y++) {
   2602	            float s = 0.0f;
   2603	            for (k = 0; k < 8; k++)
   2604	                s += k_jpeg_idct_m[y][k] * tmp[k * 8 + x];
   2605	            s += 128.0f;
   2606	            {
   2607	                int v = (int)floorf(s + 0.5f);
   2608	                if (v < 0)
   2609	                    v = 0;
   2610	                if (v > 255)
   2611	                    v = 255;
   2612	                out[(size_t)y * stride + x] = (uint8_t)v;
   2613	            }
   2614	        }
   2615	    }
  ```

- **L2601–2614** · `for` · 14 行 · 嵌套1 · 函数 `jpeg_idct`

  ```c
   2601	        for (y = 0; y < 8; y++) {
   2602	            float s = 0.0f;
   2603	            for (k = 0; k < 8; k++)
   2604	                s += k_jpeg_idct_m[y][k] * tmp[k * 8 + x];
   2605	            s += 128.0f;
   2606	            {
   2607	                int v = (int)floorf(s + 0.5f);
   2608	                if (v < 0)
   2609	                    v = 0;
   2610	                if (v > 255)
   2611	                    v = 255;
   2612	                out[(size_t)y * stride + x] = (uint8_t)v;
   2613	            }
   2614	        }
  ```

- **L2603–2604** · `for` · 2 行 · 嵌套2 · 函数 `jpeg_idct` ⚠ 嵌套2层

  ```c
   2603	            for (k = 0; k < 8; k++)
   2604	                s += k_jpeg_idct_m[y][k] * tmp[k * 8 + x];
  ```

- **L2637–2639** · `do` · 3 行 · 嵌套0 · 函数 `jpeg_next_marker`

  ```c
   2637	    do {
   2638	        c = br_u8(br);
   2639	    } while (!br->error && c != 0xFF);
  ```

- **L2639–2639** · `while` · 1 行 · 嵌套0 · 函数 `jpeg_next_marker`

  ```c
   2639	    } while (!br->error && c != 0xFF);
  ```

- **L2642–2644** · `do` · 3 行 · 嵌套0 · 函数 `jpeg_next_marker`

  ```c
   2642	    do {
   2643	        c = br_u8(br);
   2644	    } while (!br->error && c == 0xFF);
  ```

- **L2644–2644** · `while` · 1 行 · 嵌套0 · 函数 `jpeg_next_marker`

  ```c
   2644	    } while (!br->error && c == 0xFF);
  ```

- **L2663–2678** · `while` · 16 行 · 嵌套0 · 函数 `jpeg_resync`

  ```c
   2663	    while (i + 1 < br->len) {
   2664	        if (br->data[i] == 0xFF) {
   2665	            size_t j = i + 1;
   2666	            while (j < br->len && br->data[j] == 0xFF)
   2667	                j++;
   2668	            if (j >= br->len)
   2669	                break;
   2670	            if (br->data[j] != 0x00) { /* 0xFF00 is stuffed data, not a marker */
   2671	                br->pos = i;
   2672	                return 1;
   2673	            }
   2674	            i = j + 1;
   2675	            continue;
   2676	        }
   2677	        i++;
   2678	    }
  ```

- **L2666–2667** · `while` · 2 行 · 嵌套1 · 函数 `jpeg_resync`

  ```c
   2666	            while (j < br->len && br->data[j] == 0xFF)
   2667	                j++;
  ```

- **L2735–2749** · `for` · 15 行 · 嵌套0 · 函数 `jpeg_parse_sof`

  ```c
   2735	    for (i = 0; i < ncomp; i++) {
   2736	        int id = br_u8(br);
   2737	        int hv = br_u8(br);
   2738	        int tq = br_u8(br);
   2739	        st->comps[i].id = id;
   2740	        st->comps[i].h = (hv >> 4) & 0x0F;
   2741	        st->comps[i].v = hv & 0x0F;
   2742	        st->comps[i].tq = tq;
   2743	        if (st->comps[i].h == 0 || st->comps[i].v == 0)
   2744	            return 0;
   2745	        if (st->comps[i].h > st->max_h)
   2746	            st->max_h = st->comps[i].h;
   2747	        if (st->comps[i].v > st->max_v)
   2748	            st->max_v = st->comps[i].v;
   2749	    }
  ```

- **L2764–2776** · `while` · 13 行 · 嵌套0 · 函数 `jpeg_parse_dqt`

  ```c
   2764	    while (br->pos < seg_end && !br->error) {
   2765	        int pq = br_u8(br);
   2766	        int tq = pq & 0x0F;
   2767	        int prec = (pq >> 4) & 0x0F;
   2768	        int k = 0;
   2769	        if (tq > 3)
   2770	            break;
   2771	        for (k = 0; k < 64; k++) {
   2772	            int v = prec ? (int)br_u16be(br) : br_u8(br);
   2773	            st->quant[tq][k_jpeg_zigzag[k]] = v;
   2774	        }
   2775	        st->quant_valid[tq] = 1;
   2776	    }
  ```

- **L2771–2774** · `for` · 4 行 · 嵌套1 · 函数 `jpeg_parse_dqt`

  ```c
   2771	        for (k = 0; k < 64; k++) {
   2772	            int v = prec ? (int)br_u16be(br) : br_u8(br);
   2773	            st->quant[tq][k_jpeg_zigzag[k]] = v;
   2774	        }
  ```

- **L2790–2815** · `while` · 26 行 · 嵌套0 · 函数 `jpeg_parse_dht`

  ```c
   2790	    while (br->pos < seg_end && !br->error) {
   2791	        int tc_th = br_u8(br);
   2792	        int tc = (tc_th >> 4) & 0x0F;
   2793	        int th = tc_th & 0x0F;
   2794	        uint8_t counts[17] = {0};
   2795	        uint8_t values[256] = {0};
   2796	        int total = 0, k = 0;
   2797	        if (th > 3 || tc > 1)
   2798	            break;
   2799	        memset(counts, 0, sizeof(counts));
   2800	        for (k = 1; k <= 16; k++)
   2801	            counts[k] = (uint8_t)br_u8(br);
   2802	        for (k = 1; k <= 16; k++)
   2803	            total += counts[k];
   2804	        if (total > 256 || br->pos + (size_t)total > seg_end)
   2805	            break;
   2806	        for (k = 0; k < total; k++)
   2807	            values[k] = (uint8_t)br_u8(br);
   2808	        if (tc == 0) {
   2809	            jpeg_huff_build(&st->huff_dc[th], counts, values, total);
   2810	            st->huff_dc_valid[th] = 1;
   2811	        } else {
   2812	            jpeg_huff_build(&st->huff_ac[th], counts, values, total);
   2813	            st->huff_ac_valid[th] = 1;
   2814	        }
   2815	    }
  ```

- **L2800–2801** · `for` · 2 行 · 嵌套1 · 函数 `jpeg_parse_dht`

  ```c
   2800	        for (k = 1; k <= 16; k++)
   2801	            counts[k] = (uint8_t)br_u8(br);
  ```

- **L2802–2803** · `for` · 2 行 · 嵌套1 · 函数 `jpeg_parse_dht`

  ```c
   2802	        for (k = 1; k <= 16; k++)
   2803	            total += counts[k];
  ```

- **L2806–2807** · `for` · 2 行 · 嵌套1 · 函数 `jpeg_parse_dht`

  ```c
   2806	        for (k = 0; k < total; k++)
   2807	            values[k] = (uint8_t)br_u8(br);
  ```

- **L2832–2861** · `for` · 30 行 · 嵌套0 · 函数 `jpeg_init_grids`

  ```c
   2832	    for (i = 0; i < st->ncomp; i++) {
   2833	        /* Samples this component actually covers, then blocks. The true count
   2834	         * is *not* MCU-aligned: for a 4:2:0 24-pixel-wide image the luma has 3
   2835	         * block columns even though an MCU is two blocks wide. Non-interleaved
   2836	         * scans walk this true grid, so using the MCU-aligned width there makes
   2837	         * the decoder read blocks the encoder never wrote and every later block
   2838	         * in the scan lands on the wrong coefficients. */
   2839	        int sw = (st->width * st->comps[i].h + st->max_h - 1) / st->max_h;
   2840	        int sh = (st->height * st->comps[i].v + st->max_v - 1) / st->max_v;
   2841	        st->comps[i].tw = (sw + 7) / 8;
   2842	        st->comps[i].th = (sh + 7) / 8;
   2843	        if (st->comps[i].tw < 1)
   2844	            st->comps[i].tw = 1;
   2845	        if (st->comps[i].th < 1)
   2846	            st->comps[i].th = 1;
   2847	        if (!st->comps[i].coeff) {
   2848	            st->comps[i].bx = mcx * st->comps[i].h;
   2849	            st->comps[i].by = mcy * st->comps[i].v;
   2850	            if (st->comps[i].bx < 1)
   2851	                st->comps[i].bx = 1;
   2852	            if (st->comps[i].by < 1)
   2853	                st->comps[i].by = 1;
   2854	            if ((size_t)st->comps[i].bx > 65535u || (size_t)st->comps[i].by > 65535u)
   2855	                return 0;
   2856	            st->comps[i].coeff = (int *)hpe_calloc(
   2857	                (size_t)st->comps[i].bx * st->comps[i].by * 64, sizeof(int));
   2858	            if (!st->comps[i].coeff)
   2859	                return 0;
   2860	        }
   2861	    }
  ```

- **L2880–2895** · `for` · 16 行 · 嵌套0 · 函数 `jpeg_parse_scan_header`

  ```c
   2880	    for (a = 0; a < sc->nscan; a++) {
   2881	        int cs = br_u8(br);
   2882	        int tdta = br_u8(br);
   2883	        int idx = -1, c = 0;
   2884	        for (c = 0; c < st->ncomp; c++) {
   2885	            if (st->comps[c].id == cs)
   2886	                idx = c;
   2887	        }
   2888	        if (idx < 0)
   2889	            return 0;
   2890	        sc->comp[a] = idx;
   2891	        sc->dc[a] = (tdta >> 4) & 0x0F;
   2892	        sc->ac[a] = tdta & 0x0F;
   2893	        st->comps[idx].dc_tbl = sc->dc[a];
   2894	        st->comps[idx].ac_tbl = sc->ac[a];
   2895	    }
  ```

- **L2884–2887** · `for` · 4 行 · 嵌套1 · 函数 `jpeg_parse_scan_header`

  ```c
   2884	        for (c = 0; c < st->ncomp; c++) {
   2885	            if (st->comps[c].id == cs)
   2886	                idx = c;
   2887	        }
  ```

- **L2923–2924** · `for` · 2 行 · 嵌套0 · 函数 `jpeg_scan_dims`

  ```c
   2923	    for (i = 0; i < st->ncomp; i++)
   2924	        st->comps[i].dc_pred = 0; /* predictors restart with every scan */
  ```

- **L2951–2970** · `for` · 20 行 · 嵌套0 · 函数 `jpeg_decode_block_seq`

  ```c
   2951	    for (k = 1; k < 64;) {
   2952	        int rs = jpeg_huff_decode(bits, &st->huff_ac[sc->ac[ci]]);
   2953	        int r = 0, sz = 0;
   2954	        if (rs < 0)
   2955	            return 0;
   2956	        r = (rs >> 4) & 0x0F;
   2957	        sz = rs & 0x0F;
   2958	        if (sz == 0) {
   2959	            if (r == 15) {
   2960	                k += 16;
   2961	                continue;
   2962	            }
   2963	            break; /* EOB */
   2964	        }
   2965	        k += r;
   2966	        if (k > 63)
   2967	            break;
   2968	        blk[k_jpeg_zigzag[k]] = jpeg_extend(bits, sz);
   2969	        k++;
   2970	    }
  ```

- **L3031–3061** · `for` · 31 行 · 嵌套0 · 函数 `jpeg_decode_block_ac_first` ⚠ 长体31行

  ```c
   3031	    for (kk = sc->ss; kk <= sc->se && !bits->eof;) {
   3032	        int rs = jpeg_huff_decode(bits, &st->huff_ac[sc->ac[ci]]);
   3033	        int r = 0, sz = 0;
   3034	        if (rs < 0)
   3035	            return 0;
   3036	        r = (rs >> 4) & 0x0F;
   3037	        sz = rs & 0x0F;
   3038	        if (sz == 0) {
   3039	            if (r != 15) {
   3040	                /* EOBn: the band of this block is finished and so are the next
   3041	                 * 2^r + extra *blocks*. That count includes the one being
   3042	                 * decoded, so blocks still to skip is one less — forgetting the
   3043	                 * -1 silently swallows a whole block's coefficients. */
   3044	                sc->eobrun = (1 << r) - 1;
   3045	                if (r > 0) {
   3046	                    int extra = jpeg_bits(bits, r);
   3047	                    if (extra < 0)
   3048	                        return 0;
   3049	                    sc->eobrun += extra;
   3050	                }
   3051	                break;
   3052	            }
   3053	            kk += 16; /* ZRL: 16 zeros */
   3054	            continue;
   3055	        }
   3056	        kk += r;
   3057	        if (kk > sc->se)
   3058	            break;
   3059	        blk[k_jpeg_zigzag[kk]] = jpeg_extend(bits, sz) << sc->al;
   3060	        kk++;
   3061	    }
  ```

- **L3101–3116** · `for` · 16 行 · 嵌套0 · 函数 `jpeg_refine_walk` ⚠ 无界循环

  ```c
   3101	    for (;;) {
   3102	        int *coef = NULL;
   3103	        if (kk > se)
   3104	            break;
   3105	        coef = &blk[k_jpeg_zigzag[kk]];
   3106	        if (*coef != 0) {
   3107	            if (!jpeg_refine_coef(bits, coef, p1, m1)) {
   3108	                *kkp = kk;
   3109	                *rp = r;
   3110	                return 0;
   3111	            }
   3112	        } else if (--r < 0) {
   3113	            break;
   3114	        }
   3115	        kk++;
   3116	    }
  ```

- **L3141–3167** · `for` · 27 行 · 嵌套0 · 函数 `jpeg_decode_block_ac_refine`

  ```c
   3141	        for (; kk <= sc->se && !bits->eof; kk++) {
   3142	            int rs = jpeg_huff_decode(bits, &st->huff_ac[sc->ac[ci]]);
   3143	            int r = 0, sz = 0, s = 0;
   3144	            if (rs < 0)
   3145	                return 0;
   3146	            r = (rs >> 4) & 0x0F;
   3147	            sz = rs & 0x0F;
   3148	            if (sz) {
   3149	                int bit = jpeg_bits(bits, 1);
   3150	                if (bit < 0)
   3151	                    return 0;
   3152	                s = bit ? p1 : m1;
   3153	            } else if (r != 15) {
   3154	                sc->eobrun = 1 << r;
   3155	                if (r > 0) {
   3156	                    int extra = jpeg_bits(bits, r);
   3157	                    if (extra < 0)
   3158	                        return 0;
   3159	                    sc->eobrun += extra;
   3160	                }
   3161	                break;
   3162	            }
   3163	            if (!jpeg_refine_walk(bits, blk, &kk, sc->se, &r, p1, m1))
   3164	                return 0;
   3165	            if (s && kk <= sc->se)
   3166	                blk[k_jpeg_zigzag[kk]] = s;
   3167	        }
  ```

- **L3170–3174** · `for` · 5 行 · 嵌套0 · 函数 `jpeg_decode_block_ac_refine`

  ```c
   3170	    for (; kk <= sc->se && !bits->eof; kk++) {
   3171	        int *coef = &blk[k_jpeg_zigzag[kk]];
   3172	        if (*coef != 0 && !jpeg_refine_coef(bits, coef, p1, m1))
   3173	            return 0;
   3174	    }
  ```

- **L3225–3244** · `for` · 20 行 · 嵌套0 · 函数 `jpeg_scan_component`

  ```c
   3225	    for (byi = 0; byi < bv && !bits->eof; byi++) {
   3226	        int bxi = 0;
   3227	        for (bxi = 0; bxi < bh && !bits->eof; bxi++) {
   3228	            int bx = mx * bh + bxi;
   3229	            int by = my * bv + byi;
   3230	            int *blk = NULL;
   3231	            /* A block beyond the component's true extent is part of an
   3232	             * interleaved MCU but was never written to the file... except that
   3233	             * it *was*: the encoder still emits h*v blocks per MCU. Decode it so
   3234	             * the bit stream stays in phase, then throw the result away by
   3235	             * pointing at a scratch block instead of the array. Skipping the
   3236	             * decode instead desynchronises the scan. */
   3237	            if (bx >= st->comps[cc].tw || by >= st->comps[cc].th)
   3238	                blk = scratch;
   3239	            else
   3240	                blk = st->comps[cc].coeff + ((size_t)by * st->comps[cc].bx + bx) * 64;
   3241	            if (!jpeg_decode_block(st, sc, bits, ci, cc, blk))
   3242	                return 0;
   3243	        }
   3244	    }
  ```

- **L3227–3243** · `for` · 17 行 · 嵌套1 · 函数 `jpeg_scan_component`

  ```c
   3227	        for (bxi = 0; bxi < bh && !bits->eof; bxi++) {
   3228	            int bx = mx * bh + bxi;
   3229	            int by = my * bv + byi;
   3230	            int *blk = NULL;
   3231	            /* A block beyond the component's true extent is part of an
   3232	             * interleaved MCU but was never written to the file... except that
   3233	             * it *was*: the encoder still emits h*v blocks per MCU. Decode it so
   3234	             * the bit stream stays in phase, then throw the result away by
   3235	             * pointing at a scratch block instead of the array. Skipping the
   3236	             * decode instead desynchronises the scan. */
   3237	            if (bx >= st->comps[cc].tw || by >= st->comps[cc].th)
   3238	                blk = scratch;
   3239	            else
   3240	                blk = st->comps[cc].coeff + ((size_t)by * st->comps[cc].bx + bx) * 64;
   3241	            if (!jpeg_decode_block(st, sc, bits, ci, cc, blk))
   3242	                return 0;
   3243	        }
  ```

- **L3260–3261** · `while` · 2 行 · 嵌套0 · 函数 `jpeg_restart`

  ```c
   3260	    while (!bits->eof && bits->marker == 0)
   3261	        jpeg_bits(bits, 1);
  ```

- **L3268–3269** · `for` · 2 行 · 嵌套0 · 函数 `jpeg_restart`

  ```c
   3268	    for (ci = 0; ci < sc->nscan; ci++)
   3269	        st->comps[sc->comp[ci]].dc_pred = 0;
  ```

- **L3284–3294** · `for` · 11 行 · 嵌套0 · 函数 `jpeg_scan_mcus`

  ```c
   3284	    for (my = 0; my < sc->mcus_y; my++) {
   3285	        for (mx = 0; mx < sc->mcus_x; mx++, mcu++) {
   3286	            int ci = 0;
   3287	            if (st->restart_interval && mcu > 0 && (mcu % st->restart_interval) == 0)
   3288	                jpeg_restart(st, sc, bits);
   3289	            for (ci = 0; ci < sc->nscan && !bits->eof; ci++) {
   3290	                if (!jpeg_scan_component(st, sc, bits, mx, my, ci, scratch))
   3291	                    return;
   3292	            }
   3293	        }
   3294	    }
  ```

- **L3285–3293** · `for` · 9 行 · 嵌套1 · 函数 `jpeg_scan_mcus`

  ```c
   3285	        for (mx = 0; mx < sc->mcus_x; mx++, mcu++) {
   3286	            int ci = 0;
   3287	            if (st->restart_interval && mcu > 0 && (mcu % st->restart_interval) == 0)
   3288	                jpeg_restart(st, sc, bits);
   3289	            for (ci = 0; ci < sc->nscan && !bits->eof; ci++) {
   3290	                if (!jpeg_scan_component(st, sc, bits, mx, my, ci, scratch))
   3291	                    return;
   3292	            }
   3293	        }
  ```

- **L3289–3292** · `for` · 4 行 · 嵌套2 · 函数 `jpeg_scan_mcus` ⚠ 嵌套2层

  ```c
   3289	            for (ci = 0; ci < sc->nscan && !bits->eof; ci++) {
   3290	                if (!jpeg_scan_component(st, sc, bits, mx, my, ci, scratch))
   3291	                    return;
   3292	            }
  ```

- **L3334–3351** · `for` · 18 行 · 嵌套0 · 函数 `jpeg_idct_planes`

  ```c
   3334	    for (c = 0; c < st->ncomp; c++) {
   3335	        int cw = 0, ch = 0, bxi = 0, byi = 0;
   3336	        if (!st->comps[c].coeff)
   3337	            return 0;
   3338	        cw = st->comps[c].bx * 8;
   3339	        ch = st->comps[c].by * 8;
   3340	        planes[c] = (uint8_t *)hpe_alloc((size_t)cw * ch);
   3341	        if (!planes[c])
   3342	            return 0;
   3343	        plane_w[c] = cw;
   3344	        for (byi = 0; byi < st->comps[c].by; byi++) {
   3345	            for (bxi = 0; bxi < st->comps[c].bx; bxi++) {
   3346	                const int *blk = st->comps[c].coeff + ((size_t)byi * st->comps[c].bx + bxi) * 64;
   3347	                jpeg_idct(blk, planes[c] + (size_t)byi * 8 * cw + (size_t)bxi * 8, cw,
   3348	                          st->quant_valid[st->comps[c].tq] ? st->quant[st->comps[c].tq] : NULL);
   3349	            }
   3350	        }
   3351	    }
  ```

- **L3344–3350** · `for` · 7 行 · 嵌套1 · 函数 `jpeg_idct_planes`

  ```c
   3344	        for (byi = 0; byi < st->comps[c].by; byi++) {
   3345	            for (bxi = 0; bxi < st->comps[c].bx; bxi++) {
   3346	                const int *blk = st->comps[c].coeff + ((size_t)byi * st->comps[c].bx + bxi) * 64;
   3347	                jpeg_idct(blk, planes[c] + (size_t)byi * 8 * cw + (size_t)bxi * 8, cw,
   3348	                          st->quant_valid[st->comps[c].tq] ? st->quant[st->comps[c].tq] : NULL);
   3349	            }
   3350	        }
  ```

- **L3345–3349** · `for` · 5 行 · 嵌套2 · 函数 `jpeg_idct_planes` ⚠ 嵌套2层

  ```c
   3345	            for (bxi = 0; bxi < st->comps[c].bx; bxi++) {
   3346	                const int *blk = st->comps[c].coeff + ((size_t)byi * st->comps[c].bx + bxi) * 64;
   3347	                jpeg_idct(blk, planes[c] + (size_t)byi * 8 * cw + (size_t)bxi * 8, cw,
   3348	                          st->quant_valid[st->comps[c].tq] ? st->quant[st->comps[c].tq] : NULL);
   3349	            }
  ```

- **L3412–3419** · `for` · 8 行 · 嵌套0 · 函数 `jpeg_upsample_h`

  ```c
   3412	    for (y = 0; y < rows; y++) {
   3413	        const uint8_t *row = src + (size_t)y * src_w;
   3414	        for (x = 0; x < out_w; x++) {
   3415	            int i = 0, f = 0;
   3416	            jpeg_lerp_pos(x, sh, src_w, &i, &f);
   3417	            hbuf[(size_t)y * out_w + x] = jpeg_lerp(row[i], f ? row[i + 1] : row[i], f);
   3418	        }
   3419	    }
  ```

- **L3414–3418** · `for` · 5 行 · 嵌套1 · 函数 `jpeg_upsample_h`

  ```c
   3414	        for (x = 0; x < out_w; x++) {
   3415	            int i = 0, f = 0;
   3416	            jpeg_lerp_pos(x, sh, src_w, &i, &f);
   3417	            hbuf[(size_t)y * out_w + x] = jpeg_lerp(row[i], f ? row[i + 1] : row[i], f);
   3418	        }
  ```

- **L3436–3444** · `for` · 9 行 · 嵌套0 · 函数 `jpeg_upsample_v`

  ```c
   3436	    for (y = 0; y < out_h; y++) {
   3437	        int i = 0, f = 0;
   3438	        const uint8_t *r0 = NULL, *r1 = NULL;
   3439	        jpeg_lerp_pos(y, sv, src_h, &i, &f);
   3440	        r0 = hbuf + (size_t)i * out_w;
   3441	        r1 = f ? hbuf + (size_t)(i + 1) * out_w : r0;
   3442	        for (x = 0; x < out_w; x++)
   3443	            dst[(size_t)y * out_w + x] = jpeg_lerp(r0[x], r1[x], f);
   3444	    }
  ```

- **L3442–3443** · `for` · 2 行 · 嵌套1 · 函数 `jpeg_upsample_v`

  ```c
   3442	        for (x = 0; x < out_w; x++)
   3443	            dst[(size_t)y * out_w + x] = jpeg_lerp(r0[x], r1[x], f);
  ```

- **L3510–3537** · `for` · 28 行 · 嵌套0 · 函数 `jpeg_to_rgb`

  ```c
   3510	    for (y = 0; y < st->height; y++) {
   3511	        for (x = 0; x < st->width; x++) {
   3512	            int yy = planes[yc][(size_t)y * plane_w[yc] + x];
   3513	            int cb = 128, cr = 128;
   3514	            int r = 0, g = 0, b = 0;
   3515	            if (cbc >= 0)
   3516	                cb = planes[cbc][(size_t)y * plane_w[cbc] + x];
   3517	            if (crc >= 0)
   3518	                cr = planes[crc][(size_t)y * plane_w[crc] + x];
   3519	            r = yy + ((cr - 128) * 1436) / 1024;
   3520	            g = yy - ((cb - 128) * 352 + (cr - 128) * 731) / 1024;
   3521	            b = yy + ((cb - 128) * 1815) / 1024;
   3522	            if (r < 0)
   3523	                r = 0;
   3524	            if (r > 255)
   3525	                r = 255;
   3526	            if (g < 0)
   3527	                g = 0;
   3528	            if (g > 255)
   3529	                g = 255;
   3530	            if (b < 0)
   3531	                b = 0;
   3532	            if (b > 255)
   3533	                b = 255;
   3534	            pixels[(size_t)y * st->width + x] =
   3535	                pack_rgba((uint32_t)r, (uint32_t)g, (uint32_t)b, 255);
   3536	        }
   3537	    }
  ```

- **L3511–3536** · `for` · 26 行 · 嵌套1 · 函数 `jpeg_to_rgb`

  ```c
   3511	        for (x = 0; x < st->width; x++) {
   3512	            int yy = planes[yc][(size_t)y * plane_w[yc] + x];
   3513	            int cb = 128, cr = 128;
   3514	            int r = 0, g = 0, b = 0;
   3515	            if (cbc >= 0)
   3516	                cb = planes[cbc][(size_t)y * plane_w[cbc] + x];
   3517	            if (crc >= 0)
   3518	                cr = planes[crc][(size_t)y * plane_w[crc] + x];
   3519	            r = yy + ((cr - 128) * 1436) / 1024;
   3520	            g = yy - ((cb - 128) * 352 + (cr - 128) * 731) / 1024;
   3521	            b = yy + ((cb - 128) * 1815) / 1024;
   3522	            if (r < 0)
   3523	                r = 0;
   3524	            if (r > 255)
   3525	                r = 255;
   3526	            if (g < 0)
   3527	                g = 0;
   3528	            if (g > 255)
   3529	                g = 255;
   3530	            if (b < 0)
   3531	                b = 0;
   3532	            if (b > 255)
   3533	                b = 255;
   3534	            pixels[(size_t)y * st->width + x] =
   3535	                pack_rgba((uint32_t)r, (uint32_t)g, (uint32_t)b, 255);
   3536	        }
  ```

- **L3551–3599** · `for` · 49 行 · 嵌套0 · 函数 `jpeg_parse_segments` ⚠ 无界循环、长体49行

  ```c
   3551	    for (;;) {
   3552	        int marker = jpeg_next_marker(br);
   3553	        uint32_t seglen = 0;
   3554	        size_t seg_end = 0;
   3555	        if (marker < 0)
   3556	            return 0;
   3557	        if (marker == 0xD8 || marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7))
   3558	            continue;
   3559	        if (marker == 0xD9) {
   3560	            /* end of image: normal once at least one scan has been decoded,
   3561	             * premature before that */
   3562	            return st->have_scan;
   3563	        }
   3564	        seglen = br_u16be(br);
   3565	        if (br->error || seglen < 2)
   3566	            return 0;
   3567	        seg_end = br->pos + seglen - 2;
   3568	        if (seg_end > br->len)
   3569	            return 0;
   3570	
   3571	        if (marker == 0xC0 || marker == 0xC1 || marker == 0xC2) {
   3572	            if (!jpeg_parse_sof(st, br, marker))
   3573	                return 0;
   3574	        } else if (marker == 0xDB) {
   3575	            jpeg_parse_dqt(st, br, seg_end);
   3576	        } else if (marker == 0xC4) {
   3577	            jpeg_parse_dht(st, br, seg_end);
   3578	        } else if (marker == 0xDD) {
   3579	            st->restart_interval = (int)br_u16be(br);
   3580	            if (br->error)
   3581	                return 0;
   3582	        } else if (marker == 0xDA) {
   3583	            size_t entropy_start = 0;
   3584	            if (!jpeg_do_scan(st, br, &entropy_start))
   3585	                return 0;
   3586	            st->have_scan = 1;
   3587	            /* Resync from the start of this scan's entropy data. The scan loop
   3588	             * stops as soon as it has emitted the number of MCUs it computed,
   3589	             * which leaves the bit reader parked at an arbitrary point inside
   3590	             * the payload — or even past a marker it never pulled bits for. */
   3591	            if (!jpeg_resync(br, entropy_start))
   3592	                return 1; /* no further marker: the file ends here */
   3593	            continue;
   3594	        }
   3595	        /* every other segment is skipped wholesale */
   3596	        br->pos = seg_end;
   3597	        if (br->error)
   3598	            return 0;
   3599	    }
  ```

- **L3622–3625** · `for` · 4 行 · 嵌套0 · 函数 `jpeg_reconstruct`

  ```c
   3622	    for (c = 0; c < st->ncomp; c++) {
   3623	        if (!jpeg_upsample_component(st, c, planes, plane_w))
   3624	            return 0;
   3625	    }
  ```

- **L3655–3658** · `for` · 4 行 · 嵌套0 · 函数 `decode_jpeg`

  ```c
   3655	        for (c = 0; c < st.ncomp; c++) {
   3656	            hpe_free(st.comps[c].coeff);
   3657	            hpe_free(planes[c]);
   3658	        }
  ```

- **L3668–3671** · `for` · 4 行 · 嵌套0 · 函数 `decode_jpeg`

  ```c
   3668	    for (i = 0; i < st.ncomp; i++) {
   3669	        hpe_free(st.comps[i].coeff);
   3670	        hpe_free(planes[i]);
   3671	    }
  ```

- **L3769–3786** · `for` · 18 行 · 嵌套0 · 函数 `hpe_image_scale`

  ```c
   3769	    for (y = 0; y < h; y++) {
   3770	        /* sample at pixel centres so the result is symmetric */
   3771	        float sy = ((float)y + 0.5f) * (float)src->height / (float)h - 0.5f;
   3772	        int y0 = (int)floorf(sy);
   3773	        float fy = sy - (float)y0;
   3774	        int y1 = y0 + 1;
   3775	        y0 = scale_clamp(y0, src->height);
   3776	        y1 = scale_clamp(y1, src->height);
   3777	        for (x = 0; x < w; x++) {
   3778	            float sx = ((float)x + 0.5f) * (float)src->width / (float)w - 0.5f;
   3779	            int x0 = (int)floorf(sx);
   3780	            float fx = sx - (float)x0;
   3781	            int x1 = x0 + 1;
   3782	            dst[(size_t)y * w + x] =
   3783	                scale_sample(src, scale_clamp(x0, src->width), y0, scale_clamp(x1, src->width), y1,
   3784	                             fx, fy);
   3785	        }
   3786	    }
  ```

- **L3777–3785** · `for` · 9 行 · 嵌套1 · 函数 `hpe_image_scale`

  ```c
   3777	        for (x = 0; x < w; x++) {
   3778	            float sx = ((float)x + 0.5f) * (float)src->width / (float)w - 0.5f;
   3779	            int x0 = (int)floorf(sx);
   3780	            float fx = sx - (float)x0;
   3781	            int x1 = x0 + 1;
   3782	            dst[(size_t)y * w + x] =
   3783	                scale_sample(src, scale_clamp(x0, src->width), y0, scale_clamp(x1, src->width), y1,
   3784	                             fx, fy);
   3785	        }
  ```

- **L3936–3942** · `while` · 7 行 · 嵌套0 · 函数 `hpe_image_cache_free`

  ```c
   3936	    while (e) {
   3937	        ImageCacheEntry *next = e->next;
   3938	        hpe_image_free(&e->image);
   3939	        hpe_free(e->path);
   3940	        hpe_free(e);
   3941	        e = next;
   3942	    }
  ```

- **L3980–3987** · `for` · 8 行 · 嵌套0 · 函数 `hpe_image_cache_get`

  ```c
   3980	    for (e = cache->head; e; e = e->next) {
   3981	        if (e->want_w == want_w && e->want_h == want_h && e->hint == hint &&
   3982	            strcmp(e->path, path) == 0) {
   3983	            if (getenv("HPE_TRACE_IMAGE"))
   3984	                fprintf(stderr, "cache hit: %s (count=%d)\n", path, cache->count);
   3985	            return &e->image;
   3986	        }
   3987	    }
  ```

- **L4072–4073** · `while` · 2 行 · 嵌套0 · 函数 `strip_url_noise`

  ```c
   4072	    while (*s && (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r'))
   4073	        s++;
  ```

- **L4075–4076** · `while` · 2 行 · 嵌套0 · 函数 `strip_url_noise`

  ```c
   4075	    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\n' || s[n - 1] == '\r'))
   4076	        n--;
  ```

- **L4102–4104** · `for` · 3 行 · 嵌套0 · 函数 `url_scheme_colon`

  ```c
   4102	    for (i = 0; i + 1 < n; i++)
   4103	        if (buf[i] == ':')
   4104	            break;
  ```

- **L4112–4117** · `for` · 6 行 · 嵌套0 · 函数 `url_scheme_colon`

  ```c
   4112	    for (j = 0; j < i; j++) {
   4113	        char c = buf[j];
   4114	        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
   4115	              c == '+' || c == '-' || c == '.'))
   4116	            return -1;
   4117	    }
  ```

- **L4141–4142** · `while` · 2 行 · 嵌套0 · 函数 `url_resolve_scheme`

  ```c
   4141	    while (*p == '/')
   4142	        p++;
  ```

#### `src/render/hpe_pixmap.c`（1 个）

- **L93–94** · `for` · 2 行 · 嵌套0 · 函数 `hpe_pixmap_clear`

  ```c
     93	    for (i = 0; i < count; i++)
     94	        pm->pixels[i] = c;
  ```

#### `src/render/hpe_raster.c`（18 个）

- **L108–112** · `for` · 5 行 · 嵌套0 · 函数 `hpe_fill_rect_i`

  ```c
    108	        for (row = y; row < y + h; row++) {
    109	            row_ptr = pm->pixels + (size_t)row * (size_t)pm->width + x;
    110	            for (i = 0; i < w; i++)
    111	                row_ptr[i] = src;
    112	        }
  ```

- **L110–111** · `for` · 2 行 · 嵌套1 · 函数 `hpe_fill_rect_i`

  ```c
    110	            for (i = 0; i < w; i++)
    111	                row_ptr[i] = src;
  ```

- **L116–120** · `for` · 5 行 · 嵌套0 · 函数 `hpe_fill_rect_i`

  ```c
    116	    for (row = y; row < y + h; row++) {
    117	        uint32_t *row_ptr = pm->pixels + (size_t)row * (size_t)pm->width + x;
    118	        for (col = 0; col < w; col++)
    119	            row_ptr[col] = blend(row_ptr[col], src, color.a);
    120	    }
  ```

- **L118–119** · `for` · 2 行 · 嵌套1 · 函数 `hpe_fill_rect_i`

  ```c
    118	        for (col = 0; col < w; col++)
    119	            row_ptr[col] = blend(row_ptr[col], src, color.a);
  ```

- **L149–167** · `for` · 19 行 · 嵌套0 · 函数 `hpe_draw_text_mask`

  ```c
    149	    for (row = 0; row < mask->height; row++) {
    150	        int dy = top + row;
    151	        const unsigned char *cov_row = NULL;
    152	        uint32_t *dst_row = NULL;
    153	        if (dy < pm->clip_y0 || dy >= pm->clip_y1)
    154	            continue;
    155	        cov_row = mask->coverage + (size_t)row * (size_t)mask->width;
    156	        dst_row = pm->pixels + (size_t)dy * (size_t)pm->width;
    157	        for (col = 0; col < mask->width; col++) {
    158	            int dx = x + col;
    159	            uint32_t a = 0;
    160	            if (dx < pm->clip_x0 || dx >= pm->clip_x1)
    161	                continue;
    162	            if (!cov_row[col])
    163	                continue;
    164	            a = ((uint32_t)cov_row[col] * color.a) / 255u;
    165	            dst_row[dx] = blend(dst_row[dx], src, a);
    166	        }
    167	    }
  ```

- **L157–166** · `for` · 10 行 · 嵌套1 · 函数 `hpe_draw_text_mask`

  ```c
    157	        for (col = 0; col < mask->width; col++) {
    158	            int dx = x + col;
    159	            uint32_t a = 0;
    160	            if (dx < pm->clip_x0 || dx >= pm->clip_x1)
    161	                continue;
    162	            if (!cov_row[col])
    163	                continue;
    164	            a = ((uint32_t)cov_row[col] * color.a) / 255u;
    165	            dst_row[dx] = blend(dst_row[dx], src, a);
    166	        }
  ```

- **L281–293** · `for` · 13 行 · 嵌套0 · 函数 `rrect_span`

  ```c
    281	    for (py = y0; py < y1; py++) {
    282	        for (px = x0; px < x1; px++) {
    283	            float d = rrect_sdf((float)px + 0.5f, (float)py + 0.5f, cx, cy, hw, hh, r);
    284	            if (stroke) {
    285	                /* the ring spans d in [-width, 0]; distance to that band is
    286	                 * |d + width/2| - width/2 */
    287	                float band = fabsf(d + width * 0.5f) - width * 0.5f;
    288	                blend_px_pm(pm, px, py, color, 0.5f - band);
    289	            } else {
    290	                blend_px_pm(pm, px, py, color, 0.5f - d);
    291	            }
    292	        }
    293	    }
  ```

- **L282–292** · `for` · 11 行 · 嵌套1 · 函数 `rrect_span`

  ```c
    282	        for (px = x0; px < x1; px++) {
    283	            float d = rrect_sdf((float)px + 0.5f, (float)py + 0.5f, cx, cy, hw, hh, r);
    284	            if (stroke) {
    285	                /* the ring spans d in [-width, 0]; distance to that band is
    286	                 * |d + width/2| - width/2 */
    287	                float band = fabsf(d + width * 0.5f) - width * 0.5f;
    288	                blend_px_pm(pm, px, py, color, 0.5f - band);
    289	            } else {
    290	                blend_px_pm(pm, px, py, color, 0.5f - d);
    291	            }
    292	        }
  ```

- **L375–391** · `for` · 17 行 · 嵌套0 · 函数 `stop_sample`

  ```c
    375	    for (i = 1; i < n; i++) {
    376	        if (t <= stops[i].pos) {
    377	            float f = 0;
    378	            prev_pos = stops[i - 1].pos;
    379	            span = stops[i].pos - prev_pos;
    380	            f = span > 1e-6f ? (t - prev_pos) / span : 0.0f;
    381	            out->r = (uint8_t)(stops[i - 1].color.r +
    382	                               (stops[i].color.r - stops[i - 1].color.r) * f);
    383	            out->g = (uint8_t)(stops[i - 1].color.g +
    384	                               (stops[i].color.g - stops[i - 1].color.g) * f);
    385	            out->b = (uint8_t)(stops[i - 1].color.b +
    386	                               (stops[i].color.b - stops[i - 1].color.b) * f);
    387	            out->a = (uint8_t)(stops[i - 1].color.a +
    388	                               (stops[i].color.a - stops[i - 1].color.a) * f);
    389	            return;
    390	        }
    391	    }
  ```

- **L463–478** · `for` · 16 行 · 嵌套0 · 函数 `hpe_fill_linear_gradient`

  ```c
    463	    for (py = y0; py < y1; py++) {
    464	        uint32_t *row = pm->pixels + (size_t)py * (size_t)pm->width;
    465	        for (px = x0; px < x1; px++) {
    466	            float proj = ((float)px + 0.5f) * dx + ((float)py + 0.5f) * dy;
    467	            float t = (proj - t0) / len;
    468	            HpeColor c = {0};
    469	            if (t < 0.0f)
    470	                t = 0.0f;
    471	            if (t > 1.0f)
    472	                t = 1.0f;
    473	            stop_sample(stops, stop_count, t, &c);
    474	            if (c.a == 0)
    475	                continue;
    476	            row[px] = blend(row[px], hpe_argb(c), c.a);
    477	        }
    478	    }
  ```

- **L465–477** · `for` · 13 行 · 嵌套1 · 函数 `hpe_fill_linear_gradient`

  ```c
    465	        for (px = x0; px < x1; px++) {
    466	            float proj = ((float)px + 0.5f) * dx + ((float)py + 0.5f) * dy;
    467	            float t = (proj - t0) / len;
    468	            HpeColor c = {0};
    469	            if (t < 0.0f)
    470	                t = 0.0f;
    471	            if (t > 1.0f)
    472	                t = 1.0f;
    473	            stop_sample(stops, stop_count, t, &c);
    474	            if (c.a == 0)
    475	                continue;
    476	            row[px] = blend(row[px], hpe_argb(c), c.a);
    477	        }
  ```

- **L503–516** · `for` · 14 行 · 嵌套0 · 函数 `gradient_fill_scratch`

  ```c
    503	    for (py = 0; py < h; py++) {
    504	        uint32_t *row = local->pixels + (size_t)py * (size_t)w;
    505	        for (px = 0; px < w; px++) {
    506	            float proj = ((float)px + 0.5f) * dx + ((float)py + 0.5f) * dy;
    507	            float t = len > 0.0f ? (proj - t0) / len : 0.0f;
    508	            HpeColor c = {0};
    509	            if (t < 0.0f)
    510	                t = 0.0f;
    511	            if (t > 1.0f)
    512	                t = 1.0f;
    513	            stop_sample(stops, stop_count, t, &c);
    514	            row[px] = hpe_argb(c);
    515	        }
    516	    }
  ```

- **L505–515** · `for` · 11 行 · 嵌套1 · 函数 `gradient_fill_scratch`

  ```c
    505	        for (px = 0; px < w; px++) {
    506	            float proj = ((float)px + 0.5f) * dx + ((float)py + 0.5f) * dy;
    507	            float t = len > 0.0f ? (proj - t0) / len : 0.0f;
    508	            HpeColor c = {0};
    509	            if (t < 0.0f)
    510	                t = 0.0f;
    511	            if (t > 1.0f)
    512	                t = 1.0f;
    513	            stop_sample(stops, stop_count, t, &c);
    514	            row[px] = hpe_argb(c);
    515	        }
  ```

- **L547–569** · `for` · 23 行 · 嵌套0 · 函数 `gradient_composite_rrect`

  ```c
    547	    for (py = y0; py < y1; py++) {
    548	        for (px = x0; px < x1; px++) {
    549	            float d = rrect_sdf((float)px + 0.5f, (float)py + 0.5f, rcx, rcy, hw, hh, r);
    550	            float cov = 0.5f - d;
    551	            int sx = 0, sy = 0;
    552	            HpeColor c = {0};
    553	            uint32_t p = 0;
    554	            if (cov <= 0.0f)
    555	                continue;
    556	            if (cov > 1.0f)
    557	                cov = 1.0f;
    558	            sx = px - (int)floorf(rect.x) + 1;
    559	            sy = py - (int)floorf(rect.y) + 1;
    560	            if (sx < 0 || sy < 0 || sx >= w || sy >= h)
    561	                continue;
    562	            p = local->pixels[(size_t)sy * (size_t)w + (size_t)sx];
    563	            c.r = (uint8_t)((p >> 16) & 0xFFu);
    564	            c.g = (uint8_t)((p >> 8) & 0xFFu);
    565	            c.b = (uint8_t)(p & 0xFFu);
    566	            c.a = (uint8_t)((p >> 24) & 0xFFu);
    567	            blend_px_pm(pm, px, py, c, cov);
    568	        }
    569	    }
  ```

- **L548–568** · `for` · 21 行 · 嵌套1 · 函数 `gradient_composite_rrect`

  ```c
    548	        for (px = x0; px < x1; px++) {
    549	            float d = rrect_sdf((float)px + 0.5f, (float)py + 0.5f, rcx, rcy, hw, hh, r);
    550	            float cov = 0.5f - d;
    551	            int sx = 0, sy = 0;
    552	            HpeColor c = {0};
    553	            uint32_t p = 0;
    554	            if (cov <= 0.0f)
    555	                continue;
    556	            if (cov > 1.0f)
    557	                cov = 1.0f;
    558	            sx = px - (int)floorf(rect.x) + 1;
    559	            sy = py - (int)floorf(rect.y) + 1;
    560	            if (sx < 0 || sy < 0 || sx >= w || sy >= h)
    561	                continue;
    562	            p = local->pixels[(size_t)sy * (size_t)w + (size_t)sx];
    563	            c.r = (uint8_t)((p >> 16) & 0xFFu);
    564	            c.g = (uint8_t)((p >> 8) & 0xFFu);
    565	            c.b = (uint8_t)(p & 0xFFu);
    566	            c.a = (uint8_t)((p >> 24) & 0xFFu);
    567	            blend_px_pm(pm, px, py, c, cov);
    568	        }
  ```

- **L622–629** · `for` · 8 行 · 嵌套0 · 函数 `grad_fill_sampled`

  ```c
    622	    for (py = 0; py < h; py++) {
    623	        uint32_t *row = local->pixels + (size_t)py * (size_t)w;
    624	        for (px = 0; px < w; px++) {
    625	            HpeColor c = {0};
    626	            fn(ud, (float)px + 0.5f, (float)py + 0.5f, &c);
    627	            row[px] = hpe_argb(c);
    628	        }
    629	    }
  ```

- **L624–628** · `for` · 5 行 · 嵌套1 · 函数 `grad_fill_sampled`

  ```c
    624	        for (px = 0; px < w; px++) {
    625	            HpeColor c = {0};
    626	            fn(ud, (float)px + 0.5f, (float)py + 0.5f, &c);
    627	            row[px] = hpe_argb(c);
    628	        }
  ```

- **L865–878** · `for` · 14 行 · 嵌套0 · 函数 `hpe_fill_shadow`

  ```c
    865	    for (i = steps; i >= 0; i--) {
    866	        float t = (float)i / (float)steps;
    867	        float grow = blur * t;
    868	        float a = (1.0f - t) * (1.0f - t);
    869	        HpeColor c = color;
    870	        HpeRect r = hpe_rect(rect.x - grow, rect.y - grow, rect.w + grow * 2.0f,
    871	                             rect.h + grow * 2.0f);
    872	        c.a = (uint8_t)((float)color.a * a);
    873	        if (i == 0)
    874	            c.a = color.a;
    875	        if (c.a == 0)
    876	            continue;
    877	        hpe_fill_round_rect(pm, r, radius + grow, c);
    878	    }
  ```


### dom 文档树（18 个）

#### `src/dom/hpe_dom.c`（18 个）

- **L38–40** · `for` · 3 行 · 嵌套0 · 函数 `hpe_dom_add_mutation_sink`

  ```c
     38	    for (i = 0; i < g_mut_sink_count; i++)
     39	        if (g_mut_sinks[i].fn == fn && g_mut_sinks[i].ud == ud)
     40	            return; /* already installed */
  ```

- **L61–69** · `for` · 9 行 · 嵌套0 · 函数 `hpe_dom_remove_mutation_sink`

  ```c
     61	    for (i = 0; i < g_mut_sink_count; i++) {
     62	        if (g_mut_sinks[i].fn == fn && g_mut_sinks[i].ud == ud) {
     63	            int j = 0;
     64	            for (j = i; j + 1 < g_mut_sink_count; j++)
     65	                g_mut_sinks[j] = g_mut_sinks[j + 1];
     66	            g_mut_sink_count--;
     67	            return;
     68	        }
     69	    }
  ```

- **L64–65** · `for` · 2 行 · 嵌套1 · 函数 `hpe_dom_remove_mutation_sink`

  ```c
     64	            for (j = i; j + 1 < g_mut_sink_count; j++)
     65	                g_mut_sinks[j] = g_mut_sinks[j + 1];
  ```

- **L124–129** · `for` · 6 行 · 嵌套0 · 函数 `notify_sinks`

  ```c
    124	    for (i = 0; i < g_mut_sink_count; i++) {
    125	        HpeDomMutationFn fn = g_mut_sinks[i].fn;
    126	        void *ud = g_mut_sinks[i].ud;
    127	        if (fn)
    128	            fn(ud, kind, target, name, old_value, added, removed);
    129	    }
  ```

- **L292–296** · `for` · 5 行 · 嵌套0 · 函数 `hpe_dom_append`

  ```c
    292	        for (c = child->first_child; c; c = next) {
    293	            next = c->next_sibling;
    294	            hpe_dom_detach(c); /* unlinks from the fragment */
    295	            hpe_dom_append(parent, c);
    296	        }
  ```

- **L331–343** · `while` · 13 行 · 嵌套0 · 函数 `hpe_dom_detach`

  ```c
    331	    while (cur) {
    332	        if (cur == node) {
    333	            if (prev)
    334	                prev->next_sibling = cur->next_sibling;
    335	            else
    336	                owner->first_child = cur->next_sibling;
    337	            if (owner->last_child == cur)
    338	                owner->last_child = prev;
    339	            break;
    340	        }
    341	        prev = cur;
    342	        cur = cur->next_sibling;
    343	    }
  ```

- **L364–366** · `for` · 3 行 · 嵌套0 · 函数 `is_child_of`

  ```c
    364	    for (c = parent->first_child; c; c = c->next_sibling)
    365	        if (c == ref)
    366	            return 1;
  ```

- **L391–395** · `for` · 5 行 · 嵌套0 · 函数 `hpe_dom_insert_before`

  ```c
    391	        for (c = child->first_child; c; c = next) {
    392	            next = c->next_sibling;
    393	            hpe_dom_detach(c);
    394	            hpe_dom_insert_before(parent, c, ref);
    395	        }
  ```

- **L473–474** · `for` · 2 行 · 嵌套0 · 函数 `hpe_dom_clone`

  ```c
    473	        for (i = 0; i < node->attr_count; i++)
    474	            hpe_dom_set_attr(copy, node->attrs[i].name, node->attrs[i].value);
  ```

- **L479–480** · `for` · 2 行 · 嵌套0 · 函数 `hpe_dom_clone`

  ```c
    479	        for (c = node->first_child; c; c = c->next_sibling)
    480	            hpe_dom_append(copy, hpe_dom_clone(c, 1));
  ```

- **L500–503** · `for` · 4 行 · 嵌套0 · 函数 `hpe_dom_attr`

  ```c
    500	    for (i = 0; i < node->attr_count; i++) {
    501	        if (hpe_str_ieq(node->attrs[i].name, name))
    502	            return node->attrs[i].value;
    503	    }
  ```

- **L522–526** · `for` · 5 行 · 嵌套0 · 函数 `hpe_dom_prev_sibling`

  ```c
    522	    for (p = node->parent->first_child; p; p = p->next_sibling) {
    523	        if (p == node)
    524	            return (HpeDomNode *)prev;
    525	        prev = p;
    526	    }
  ```

- **L546–555** · `for` · 10 行 · 嵌套0 · 函数 `hpe_dom_set_attr`

  ```c
    546	    for (i = 0; i < node->attr_count; i++) {
    547	        if (hpe_str_ieq(node->attrs[i].name, name)) {
    548	            char *old = hpe_strdup(node->attrs[i].value);
    549	            hpe_free(node->attrs[i].value);
    550	            node->attrs[i].value = hpe_strdup(value ? value : "");
    551	            notify_attr(node, name, old);
    552	            hpe_free(old);
    553	            return;
    554	        }
    555	    }
  ```

- **L579–592** · `for` · 14 行 · 嵌套0 · 函数 `hpe_dom_remove_attr`

  ```c
    579	    for (i = 0; i < node->attr_count; i++) {
    580	        if (hpe_str_ieq(node->attrs[i].name, name)) {
    581	            char *old = hpe_strdup(node->attrs[i].value);
    582	            int j = 0;
    583	            hpe_free(node->attrs[i].name);
    584	            hpe_free(node->attrs[i].value);
    585	            for (j = i; j + 1 < node->attr_count; j++)
    586	                node->attrs[j] = node->attrs[j + 1];
    587	            node->attr_count--;
    588	            notify_attr(node, name, old);
    589	            hpe_free(old);
    590	            return;
    591	        }
    592	    }
  ```

- **L585–586** · `for` · 2 行 · 嵌套1 · 函数 `hpe_dom_remove_attr`

  ```c
    585	            for (j = i; j + 1 < node->attr_count; j++)
    586	                node->attrs[j] = node->attrs[j + 1];
  ```

- **L638–644** · `for` · 7 行 · 嵌套0 · 函数 `hpe_dom_find_tag`

  ```c
    638	    for (child = root->first_child; child; child = child->next_sibling) {
    639	        if (child->type == HPE_NODE_ELEMENT && hpe_str_ieq(child->tag, tag))
    640	            return child;
    641	        found = hpe_dom_find_tag(child, tag);
    642	        if (found)
    643	            return found;
    644	    }
  ```

- **L678–681** · `for` · 4 行 · 嵌套0 · 函数 `hpe_dom_free`

  ```c
    678	    for (child = node->first_child; child; child = next) {
    679	        next = child->next_sibling;
    680	        hpe_dom_free(child);
    681	    }
  ```

- **L682–685** · `for` · 4 行 · 嵌套0 · 函数 `hpe_dom_free`

  ```c
    682	    for (i = 0; i < node->attr_count; i++) {
    683	        hpe_free(node->attrs[i].name);
    684	        hpe_free(node->attrs[i].value);
    685	    }
  ```


### html 解析（32 个）

#### `src/html/hpe_encoding.c`（8 个）

- **L29–30** · `for` · 2 行 · 嵌套0 · 函数 `encoding_from_label`

  ```c
     29	    for (i = 0; i < len; i++)
     30	        buf[i] = (char)hpe_ascii_lower((unsigned char)label[i]);
  ```

- **L67–94** · `for` · 28 行 · 嵌套0 · 函数 `sniff_meta_charset`

  ```c
     67	    for (i = 0; i + 7 <= limit; i++) {
     68	        if (hpe_str_ieq_n(raw + i, "charset", 7)) {
     69	            size_t p = i + 7;
     70	            char quote = 0;
     71	            size_t start = 0;
     72	            while (p < limit && (raw[p] == ' ' || raw[p] == '\t' || raw[p] == '\n' ||
     73	                                 raw[p] == '\r' || raw[p] == '\f'))
     74	                p++;
     75	            if (p >= limit || raw[p] != '=')
     76	                continue;
     77	            p++;
     78	            while (p < limit && (raw[p] == ' ' || raw[p] == '\t' || raw[p] == '\n' ||
     79	                                 raw[p] == '\r' || raw[p] == '\f'))
     80	                p++;
     81	            if (p < limit && (raw[p] == '"' || raw[p] == '\''))
     82	                quote = raw[p++];
     83	            start = p;
     84	            while (p < limit && raw[p] != quote &&
     85	                   (quote || (raw[p] != ';' && raw[p] != ' ' && raw[p] != '\t' &&
     86	                              raw[p] != '\n' && raw[p] != '\r' && raw[p] != '>')))
     87	                p++;
     88	            if (p > start) {
     89	                if (found)
     90	                    *found = 1;
     91	                return encoding_from_label(raw + start, p - start);
     92	            }
     93	        }
     94	    }
  ```

- **L72–74** · `while` · 3 行 · 嵌套1 · 函数 `sniff_meta_charset`

  ```c
     72	            while (p < limit && (raw[p] == ' ' || raw[p] == '\t' || raw[p] == '\n' ||
     73	                                 raw[p] == '\r' || raw[p] == '\f'))
     74	                p++;
  ```

- **L78–80** · `while` · 3 行 · 嵌套1 · 函数 `sniff_meta_charset`

  ```c
     78	            while (p < limit && (raw[p] == ' ' || raw[p] == '\t' || raw[p] == '\n' ||
     79	                                 raw[p] == '\r' || raw[p] == '\f'))
     80	                p++;
  ```

- **L84–87** · `while` · 4 行 · 嵌套1 · 函数 `sniff_meta_charset`

  ```c
     84	            while (p < limit && raw[p] != quote &&
     85	                   (quote || (raw[p] != ';' && raw[p] != ' ' && raw[p] != '\t' &&
     86	                              raw[p] != '\n' && raw[p] != '\r' && raw[p] != '>')))
     87	                p++;
  ```

- **L114–153** · `while` · 40 行 · 嵌套0 · 函数 `is_valid_utf8` ⚠ 长体40行

  ```c
    114	    while (i < len) {
    115	        unsigned char c = (unsigned char)s[i];
    116	        int extra = 0, k = 0;
    117	        uint32_t cp = 0;
    118	        if (c < 0x80) {
    119	            i++;
    120	            continue;
    121	        }
    122	        if ((c & 0xE0) == 0xC0) {
    123	            extra = 1;
    124	            cp = c & 0x1F;
    125	        } else if ((c & 0xF0) == 0xE0) {
    126	            extra = 2;
    127	            cp = c & 0x0F;
    128	        } else if ((c & 0xF8) == 0xF0) {
    129	            extra = 3;
    130	            cp = c & 0x07;
    131	        } else {
    132	            return 0; /* stray continuation or 5+ byte lead */
    133	        }
    134	        if (i + (size_t)extra >= len)
    135	            return 0;
    136	        for (k = 1; k <= extra; k++) {
    137	            unsigned char cc = (unsigned char)s[i + (size_t)k];
    138	            if ((cc & 0xC0) != 0x80)
    139	                return 0;
    140	            cp = (cp << 6) | (cc & 0x3F);
    141	        }
    142	        if (extra == 1 && cp < 0x80)
    143	            return 0;
    144	        if (extra == 2 && cp < 0x800)
    145	            return 0;
    146	        if (extra == 3 && cp < 0x10000)
    147	            return 0;
    148	        if (cp > 0x10FFFF)
    149	            return 0;
    150	        if (cp >= 0xD800 && cp <= 0xDFFF)
    151	            return 0;
    152	        i += (size_t)extra + 1;
    153	    }
  ```

- **L136–141** · `for` · 6 行 · 嵌套1 · 函数 `is_valid_utf8`

  ```c
    136	        for (k = 1; k <= extra; k++) {
    137	            unsigned char cc = (unsigned char)s[i + (size_t)k];
    138	            if ((cc & 0xC0) != 0x80)
    139	                return 0;
    140	            cp = (cp << 6) | (cc & 0x3F);
    141	        }
  ```

- **L177–201** · `while` · 25 行 · 嵌套0 · 函数 `utf16_to_utf8`

  ```c
    177	    while (i + 2 <= len) {
    178	        uint32_t u = 0;
    179	        if (big_endian)
    180	            u = ((uint32_t)(unsigned char)raw[i] << 8) | (unsigned char)raw[i + 1];
    181	        else
    182	            u = ((uint32_t)(unsigned char)raw[i + 1] << 8) | (unsigned char)raw[i];
    183	        i += 2;
    184	        if (u >= 0xD800 && u <= 0xDBFF && i + 2 <= len) {
    185	            uint32_t lo = 0;
    186	            if (big_endian)
    187	                lo = ((uint32_t)(unsigned char)raw[i] << 8) | (unsigned char)raw[i + 1];
    188	            else
    189	                lo = ((uint32_t)(unsigned char)raw[i + 1] << 8) | (unsigned char)raw[i];
    190	            if (lo >= 0xDC00 && lo <= 0xDFFF) {
    191	                u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
    192	                i += 2;
    193	            }
    194	        }
    195	        {
    196	            char tmp[4];
    197	            int n = hpe_utf8_encode(u, tmp);
    198	            memcpy(out + o, tmp, (size_t)n);
    199	            o += (size_t)n;
    200	        }
    201	    }
  ```

#### `src/html/hpe_html.c`（24 个）

- **L58–61** · `for` · 4 行 · 嵌套0 · 函数 `in_list`

  ```c
     58	    for (i = 0; list[i]; i++) {
     59	        if (strcmp(list[i], tag) == 0)
     60	            return 1;
     61	    }
  ```

- **L105–108** · `for` · 4 行 · 嵌套0 · 函数 `entity_named`

  ```c
    105	    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
    106	        if (!strcmp(name, table[i].name))
    107	            return table[i].value;
    108	    }
  ```

- **L147–157** · `for` · 11 行 · 嵌套0 · 函数 `decode_one_entity`

  ```c
    147	        for (; *p; p++) {
    148	            int d = 0;
    149	            if (*p >= '0' && *p <= '9')
    150	                d = *p - '0';
    151	            else if (base == 16 && hpe_ascii_lower((unsigned char)*p) >= 'a' &&
    152	                     hpe_ascii_lower((unsigned char)*p) <= 'f')
    153	                d = hpe_ascii_lower((unsigned char)*p) - 'a' + 10;
    154	            else
    155	                return 0;
    156	            cp = cp * (uint32_t)base + (uint32_t)d;
    157	        }
  ```

- **L192–210** · `while` · 19 行 · 嵌套0 · 函数 `decode_entities`

  ```c
    192	    while (i < len) {
    193	        if (s[i] == '&') {
    194	            size_t semi = i + 1;
    195	            char rep[4] = {0};
    196	            int rn = 0;
    197	            while (semi < len && semi - i < 12 && s[semi] != ';')
    198	                semi++;
    199	            rn = (semi < len && semi > i + 1)
    200	                     ? decode_one_entity(s + i + 1, semi - i, rep)
    201	                     : 0;
    202	            if (rn > 0) {
    203	                memcpy(out + o, rep, (size_t)rn);
    204	                o += (size_t)rn;
    205	                i = semi + 1;
    206	                continue;
    207	            }
    208	        }
    209	        out[o++] = s[i++];
    210	    }
  ```

- **L197–198** · `while` · 2 行 · 嵌套1 · 函数 `decode_entities`

  ```c
    197	            while (semi < len && semi - i < 12 && s[semi] != ';')
    198	                semi++;
  ```

- **L291–296** · `while` · 6 行 · 嵌套0 · 函数 `stack_pop_to`

  ```c
    291	    while (p->stack.count > 0) {
    292	        HpeDomNode *top = p->stack.items[p->stack.count - 1];
    293	        p->stack.count--;
    294	        if (top == node)
    295	            break;
    296	    }
  ```

- **L310–313** · `for` · 4 行 · 嵌套0 · 函数 `all_whitespace`

  ```c
    310	    for (; *s; s++) {
    311	        if (!hpe_is_space(*s))
    312	            return 0;
    313	    }
  ```

- **L368–372** · `for` · 5 行 · 嵌套0 · 函数 `nearest_table`

  ```c
    368	    for (i = p->stack.count - 1; i >= 0; i--) {
    369	        HpeDomNode *n = p->stack.items[i];
    370	        if (n->type == HPE_NODE_ELEMENT && !strcmp(n->tag, "table"))
    371	            return n;
    372	    }
  ```

- **L467–468** · `while` · 2 行 · 嵌套0 · 函数 `skip_spaces`

  ```c
    467	    while (p->pos < p->len && hpe_is_space(p->src[p->pos]))
    468	        p->pos++;
  ```

- **L485–489** · `while` · 5 行 · 嵌套0 · 函数 `read_name`

  ```c
    485	    while (p->pos < p->len && is_name_char(p->src[p->pos])) {
    486	        if ((size_t)n + 1 < cap)
    487	            out[n++] = (char)hpe_ascii_lower((unsigned char)p->src[p->pos]);
    488	        p->pos++;
    489	    }
  ```

- **L503–504** · `while` · 2 行 · 嵌套0 · 函数 `skip_to_tag_end`

  ```c
    503	    while (p->pos < p->len && p->src[p->pos] != '>')
    504	        p->pos++;
  ```

- **L526–534** · `for` · 9 行 · 嵌套0 · 函数 `find_ci`

  ```c
    526	    for (i = from; i + nlen <= hay_len; i++) {
    527	        for (j = 0; j < nlen; j++) {
    528	            if (hpe_ascii_lower((unsigned char)hay[i + j]) !=
    529	                hpe_ascii_lower((unsigned char)needle[j]))
    530	                break;
    531	        }
    532	        if (j == nlen)
    533	            return i;
    534	    }
  ```

- **L527–531** · `for` · 5 行 · 嵌套1 · 函数 `find_ci`

  ```c
    527	        for (j = 0; j < nlen; j++) {
    528	            if (hpe_ascii_lower((unsigned char)hay[i + j]) !=
    529	                hpe_ascii_lower((unsigned char)needle[j]))
    530	                break;
    531	        }
  ```

- **L585–593** · `for` · 9 行 · 嵌套0 · 函数 `open_select`

  ```c
    585	    for (i = p->stack.count - 1; i >= 0; i--) {
    586	        HpeDomNode *n = p->stack.items[i];
    587	        if (n->type != HPE_NODE_ELEMENT)
    588	            continue;
    589	        if (!strcmp(n->tag, "select"))
    590	            return n;
    591	        if (!strcmp(n->tag, "table") || !strcmp(n->tag, "template"))
    592	            break; /* select scope boundary */
    593	    }
  ```

- **L654–657** · `for` · 4 行 · 嵌套0 · 函数 `closes_open_element`

  ```c
    654	    for (i = 0; i < sizeof(k_close_rules) / sizeof(k_close_rules[0]); i++) {
    655	        if (!strcmp(k_close_rules[i].open_tag, open_tag))
    656	            return in_list(k_close_rules[i].triggers, tag);
    657	    }
  ```

- **L677–684** · `while` · 8 行 · 嵌套0 · 函数 `auto_close_for_start`

  ```c
    677	    while (guard++ < 64) {
    678	        HpeDomNode *top = stack_top(&p->stack);
    679	        if (!top || top->type != HPE_NODE_ELEMENT)
    680	            break;
    681	        if (!closes_open_element(top->tag, tag))
    682	            break;
    683	        p->stack.count--;
    684	    }
  ```

- **L757–758** · `for` · 2 行 · 嵌套0 · 函数 `handle_implied_container`

  ```c
    757	    for (i = 0; i < node->attr_count; i++)
    758	        hpe_dom_set_attr(target, node->attrs[i].name, node->attrs[i].value);
  ```

- **L846–847** · `while` · 2 行 · 嵌套0 · 函数 `handle_end_tag`

  ```c
    846	        while (p->stack.count > 0 && stack_top(&p->stack) != p->html)
    847	            p->stack.count--;
  ```

- **L860–866** · `for` · 7 行 · 嵌套0 · 函数 `handle_end_tag`

  ```c
    860	    for (i = p->stack.count - 1; i >= 0; i--) {
    861	        HpeDomNode *node = p->stack.items[i];
    862	        if (node->type == HPE_NODE_ELEMENT && hpe_str_ieq(node->tag, tag)) {
    863	            p->stack.count = i;
    864	            return;
    865	        }
    866	    }
  ```

- **L887–931** · `while` · 45 行 · 嵌套0 · 函数 `parse_attributes` ⚠ 长体45行

  ```c
    887	    while (p->pos < p->len) {
    888	        char aname[64] = {0};
    889	        int an = 0;
    890	        char *aval = NULL;
    891	
    892	        skip_spaces(p);
    893	        if (p->pos >= p->len)
    894	            break;
    895	        if (p->src[p->pos] == '>') {
    896	            p->pos++;
    897	            break;
    898	        }
    899	        if (p->src[p->pos] == '/') {
    900	            *self_closing = 1;
    901	            p->pos++;
    902	            continue;
    903	        }
    904	
    905	        an = read_name(p, aname, sizeof(aname));
    906	        skip_spaces(p);
    907	        if (p->pos < p->len && p->src[p->pos] == '=') {
    908	            p->pos++;
    909	            skip_spaces(p);
    910	            if (p->pos < p->len && (p->src[p->pos] == '"' || p->src[p->pos] == '\'')) {
    911	                char quote = p->src[p->pos++];
    912	                size_t vstart = p->pos;
    913	                while (p->pos < p->len && p->src[p->pos] != quote)
    914	                    p->pos++;
    915	                aval = decode_entities(p->src + vstart, p->pos - vstart, NULL);
    916	                if (p->pos < p->len)
    917	                    p->pos++;
    918	            } else {
    919	                size_t vstart = p->pos;
    920	                size_t dlen = 0;
    921	                while (p->pos < p->len && !hpe_is_space(p->src[p->pos]) &&
    922	                       p->src[p->pos] != '>')
    923	                    p->pos++;
    924	                aval = decode_entities(p->src + vstart, p->pos - vstart, &dlen);
    925	            }
    926	        }
    927	        if (an > 0)
    928	            hpe_dom_set_attr(node, aname, aval ? aval : "");
    929	        if (aval)
    930	            hpe_free(aval);
    931	    }
  ```

- **L913–914** · `while` · 2 行 · 嵌套1 · 函数 `parse_attributes`

  ```c
    913	                while (p->pos < p->len && p->src[p->pos] != quote)
    914	                    p->pos++;
  ```

- **L921–923** · `while` · 3 行 · 嵌套1 · 函数 `parse_attributes`

  ```c
    921	                while (p->pos < p->len && !hpe_is_space(p->src[p->pos]) &&
    922	                       p->src[p->pos] != '>')
    923	                    p->pos++;
  ```

- **L1093–1094** · `while` · 2 行 · 嵌套0 · 函数 `parse_step`

  ```c
   1093	        while (p->pos < p->len && p->src[p->pos] != '<')
   1094	            p->pos++;
  ```

- **L1129–1130** · `while` · 2 行 · 嵌套0 · 函数 `hpe_html_parse`

  ```c
   1129	    while (p.pos < p.len)
   1130	        parse_step(&p);
  ```


### css 样式（226 个）

#### `src/css/hpe_anim.c`（20 个）

- **L18–19** · `while` · 2 行 · 嵌套0 · 函数 `anim_ws`

  ```c
     18	    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
     19	        p++;
  ```

- **L36–45** · `while` · 10 行 · 嵌套0 · 函数 `anim_word_len`

  ```c
     36	    while (p[n]) {
     37	        char c = p[n];
     38	        if (depth == 0 && (c == ',' || c == ' ' || c == '\t' || c == '\n' || c == '\r'))
     39	            break;
     40	        if (c == '(')
     41	            depth++;
     42	        else if (c == ')' && depth > 0)
     43	            depth--;
     44	        n++;
     45	    }
  ```

- **L77–80** · `for` · 4 行 · 嵌套0 · 函数 `anim_word_is_time`

  ```c
     77	    for (; i < len; i++) {
     78	        if ((p[i] < '0' || p[i] > '9') && p[i] != '.')
     79	            return 0;
     80	    }
  ```

- **L119–122** · `for` · 4 行 · 嵌套0 · 函数 `hpe_anim_prop_from_name`

  ```c
    119	    for (i = 0; i < sizeof(k_map) / sizeof(k_map[0]); i++) {
    120	        if (strlen(k_map[i].name) == len && hpe_str_ieq_n(name, k_map[i].name, len))
    121	            return k_map[i].prop;
    122	    }
  ```

- **L185–198** · `for` · 14 行 · 嵌套0 · 函数 `bezier_solve_t`

  ```c
    185	    for (i = 0; i < 8; i++) {
    186	        float cx = bezier_axis(x1, x2, t) - x;
    187	        float d = 3.0f * (1.0f - t) * (1.0f - t) * x1 + 6.0f * (1.0f - t) * t * (x2 - x1) +
    188	                  3.0f * t * t * (1.0f - x2);
    189	        if (fabsf(cx) < 1e-5f)
    190	            return t;
    191	        if (fabsf(d) < 1e-6f)
    192	            break;
    193	        t -= cx / d;
    194	        if (t < 0.0f)
    195	            t = 0.0f;
    196	        if (t > 1.0f)
    197	            t = 1.0f;
    198	    }
  ```

- **L201–207** · `for` · 7 行 · 嵌套0 · 函数 `bezier_solve_t`

  ```c
    201	        for (i = 0; i < 32; i++) {
    202	            float mid = (lo + hi) * 0.5f;
    203	            if (bezier_axis(x1, x2, mid) < x)
    204	                lo = mid;
    205	            else
    206	                hi = mid;
    207	        }
  ```

- **L295–296** · `while` · 2 行 · 嵌套0 · 函数 `hpe_anim_parse_easing`

  ```c
    295	        while (tn > 0 && (tail[tn - 1] == ')' || tail[tn - 1] == ';'))
    296	            tail[--tn] = '\0';
  ```

- **L421–437** · `while` · 17 行 · 嵌套0 · 函数 `trans_item`

  ```c
    421	    while (q < end) {
    422	        int wl = 0;
    423	        q = anim_ws(q);
    424	        if (q >= end || *q == ',')
    425	            break;
    426	        wl = anim_word_len(q);
    427	        if (wl > len)
    428	            break;
    429	        if (anim_word_is_time(q, wl))
    430	            anim_tok_time(q, wl, &times, &dur, &delay);
    431	        else if (wl > 0 && (hpe_str_ieq_n(q, "cubic", 5) || hpe_str_ieq_n(q, "steps", 5)))
    432	            trans_tok_ease_group(q, wl, &ease);
    433	        else if (!strchr(q, '('))
    434	            trans_tok_ident(q, wl, &ease, &prop);
    435	        seen = 1;
    436	        q += wl;
    437	    }
  ```

- **L461–469** · `while` · 9 行 · 嵌套0 · 函数 `anim_next_segment`

  ```c
    461	    while (*p) {
    462	        if (*p == ',' && depth == 0)
    463	            break;
    464	        if (*p == '(')
    465	            depth++;
    466	        else if (*p == ')' && depth > 0)
    467	            depth--;
    468	        p++;
    469	    }
  ```

- **L485–491** · `while` · 7 行 · 嵌套0 · 函数 `hpe_anim_parse_transition_shorthand`

  ```c
    485	    while (*p && slot < HPE_TRANS_MAX) {
    486	        const char *seg = anim_next_segment(p);
    487	        HpeTransition t = {0};
    488	        if (seg > p && trans_item(p, (int)(seg - p), &t))
    489	            trans_store(d, slot++, t.prop, t.duration, t.delay, &t.easing);
    490	        p = (*seg == ',') ? anim_ws(seg + 1) : seg;
    491	    }
  ```

- **L511–540** · `while` · 30 行 · 嵌套0 · 函数 `hpe_anim_parse_transition_longhand`

  ```c
    511	    while (*p && slot < HPE_TRANS_MAX) {
    512	        const char *seg = anim_next_segment(p);
    513	        char buf[96] = {0};
    514	        int n = 0;
    515	        if (seg == p) {
    516	            p = (*seg == ',') ? anim_ws(seg + 1) : seg;
    517	            continue;
    518	        }
    519	        n = (int)(seg - p);
    520	        n = n < (int)sizeof(buf) - 1 ? n : (int)sizeof(buf) - 1;
    521	        memcpy(buf, p, (size_t)n);
    522	        buf[n] = '\0';
    523	        if (is_dur || is_delay) {
    524	            float sec = 0;
    525	            hpe_anim_parse_time(buf, &sec);
    526	            if (is_dur)
    527	                d->transitions[slot].duration = sec;
    528	            else
    529	                d->transitions[slot].delay = sec;
    530	        } else if (is_ease) {
    531	            hpe_anim_parse_easing(buf, &d->transitions[slot].easing);
    532	        } else {
    533	            int id = hpe_anim_prop_from_name(buf, (size_t)n);
    534	            d->transitions[slot].prop = id;
    535	        }
    536	        if (slot >= d->transition_count)
    537	            d->transition_count = slot + 1;
    538	        slot++;
    539	        p = (*seg == ',') ? anim_ws(seg + 1) : seg;
    540	    }
  ```

- **L666–683** · `while` · 18 行 · 嵌套0 · 函数 `anim_item`

  ```c
    666	    while (q < end) {
    667	        int wl = 0;
    668	        q = anim_ws(q);
    669	        if (q >= end || *q == ',')
    670	            break;
    671	        wl = anim_word_len(q);
    672	        if (wl > len)
    673	            break;
    674	        if (anim_word_is_time(q, wl)) {
    675	            anim_tok_time(q, wl, &times, &a->duration, &a->delay);
    676	        } else if (wl > 0 && *q != '"') {
    677	            char buf[96] = {0};
    678	            int n = anim_tok(q, wl, buf, (int)sizeof(buf));
    679	            anim_kw(buf, n, a, &name_set);
    680	        }
    681	        seen = 1;
    682	        q += wl;
    683	    }
  ```

- **L699–705** · `while` · 7 行 · 嵌套0 · 函数 `hpe_anim_parse_animation_shorthand`

  ```c
    699	    while (*p && slot < HPE_ANIM_MAX) {
    700	        const char *seg = anim_next_segment(p);
    701	        HpeAnimDecl a = {0};
    702	        if (seg > p && anim_item(p, (int)(seg - p), &a))
    703	            anim_store(d, slot++, &a);
    704	        p = (*seg == ',') ? anim_ws(seg + 1) : seg;
    705	    }
  ```

- **L717–736** · `while` · 20 行 · 嵌套0 · 函数 `anim_parse_names`

  ```c
    717	    while (*p && slot < HPE_ANIM_MAX) {
    718	        int wl = anim_word_len(p);
    719	        if (wl == 0 || *p == ',') {
    720	            p++;
    721	            continue;
    722	        }
    723	        if (!(wl == 4 && hpe_str_ieq_n(p, "none", 4))) {
    724	            int n = wl < HPE_ANIM_NAME_MAX - 1 ? wl : HPE_ANIM_NAME_MAX - 1;
    725	            memcpy(d->anims[slot].name, p, (size_t)n);
    726	            d->anims[slot].name[n] = '\0';
    727	        } else {
    728	            d->anims[slot].name[0] = '\0';
    729	        }
    730	        if (slot >= d->anim_count)
    731	            d->anim_count = slot + 1;
    732	        slot++;
    733	        p = anim_ws(p + wl);
    734	        if (*p == ',')
    735	            p = anim_ws(p + 1);
    736	    }
  ```

- **L785–801** · `while` · 17 行 · 嵌套0 · 函数 `hpe_anim_parse_animation_longhand`

  ```c
    785	    while (*p && slot < HPE_ANIM_MAX) {
    786	        int wl = anim_word_len(p);
    787	        char buf[96] = {0};
    788	        int n = 0;
    789	        if (wl == 0 || *p == ',') {
    790	            p++;
    791	            continue;
    792	        }
    793	        n = anim_tok(p, wl, buf, (int)sizeof(buf));
    794	        anim_long_token(prop, buf, n, &d->anims[slot]);
    795	        if (slot >= d->anim_count)
    796	            d->anim_count = slot + 1;
    797	        slot++;
    798	        p = anim_ws(p + wl);
    799	        if (*p == ',')
    800	            p = anim_ws(p + 1);
    801	    }
  ```

- **L814–817** · `for` · 4 行 · 嵌套0 · 函数 `hpe_anim_find_keyframes`

  ```c
    814	    for (i = 0; i < sheet->kf_count; i++) {
    815	        if (!strcmp(sheet->kf[i].name, name))
    816	            return &sheet->kf[i];
    817	    }
  ```

- **L830–834** · `for` · 5 行 · 嵌套0 · 函数 `hpe_anim_sheet_keyframes_slot`

  ```c
    830	        for (i = 0; i < kf->stop_count; i++) {
    831	            if (kf->stops[i].decl)
    832	                hpe_free(kf->stops[i].decl);
    833	            kf->stops[i].decl = NULL;
    834	        }
  ```

- **L962–967** · `for` · 6 行 · 嵌套0 · 函数 `value_lerp_colors`

  ```c
    962	    for (i = 0; i < 4; i++) {
    963	        out->colors[i].r = (uint8_t)(a->colors[i].r + (b->colors[i].r - a->colors[i].r) * t);
    964	        out->colors[i].g = (uint8_t)(a->colors[i].g + (b->colors[i].g - a->colors[i].g) * t);
    965	        out->colors[i].b = (uint8_t)(a->colors[i].b + (b->colors[i].b - a->colors[i].b) * t);
    966	        out->colors[i].a = (uint8_t)(a->colors[i].a + (b->colors[i].a - a->colors[i].a) * t);
    967	    }
  ```

- **L1031–1032** · `while` · 2 行 · 嵌套0 · 函数 `value_lerp_transform`

  ```c
   1031	        while (da > 3.14159265f)
   1032	            da -= 6.28318531f;
  ```

- **L1033–1034** · `while` · 2 行 · 嵌套0 · 函数 `value_lerp_transform`

  ```c
   1033	        while (da < -3.14159265f)
   1034	            da += 6.28318531f;
  ```

#### `src/css/hpe_css.c`（206 个）

- **L66–71** · `for` · 6 行 · 嵌套0 · 函数 `style_init_box`

  ```c
     66	    for (i = 0; i < 4; i++) {
     67	        s->margin[i] = hpe_len_px(0.0f);
     68	        s->padding[i] = hpe_len_px(0.0f);
     69	        s->border_colors[i] = hpe_rgba(0, 0, 0, 0);
     70	        s->inset[i] = hpe_len_auto();
     71	    }
  ```

- **L179–201** · `while` · 23 行 · 嵌套0 · 函数 `split_ws`

  ```c
    179	    while (*p) {
    180	        while (*p && hpe_is_space(*p))
    181	            p++;
    182	        if (!*p)
    183	            break;
    184	        if (n < max)
    185	            out[n++] = p;
    186	        /* keep `func(a, b, c)` whitespace inside the parens as one token */
    187	        depth = 0;
    188	        while (*p) {
    189	            if (*p == '(')
    190	                depth++;
    191	            else if (*p == ')') {
    192	                if (depth > 0)
    193	                    depth--;
    194	            } else if (hpe_is_space(*p) && depth <= 0) {
    195	                break;
    196	            }
    197	            p++;
    198	        }
    199	        if (*p)
    200	            *p++ = '\0';
    201	    }
  ```

- **L180–181** · `while` · 2 行 · 嵌套1 · 函数 `split_ws`

  ```c
    180	        while (*p && hpe_is_space(*p))
    181	            p++;
  ```

- **L188–198** · `while` · 11 行 · 嵌套1 · 函数 `split_ws`

  ```c
    188	        while (*p) {
    189	            if (*p == '(')
    190	                depth++;
    191	            else if (*p == ')') {
    192	                if (depth > 0)
    193	                    depth--;
    194	            } else if (hpe_is_space(*p) && depth <= 0) {
    195	                break;
    196	            }
    197	            p++;
    198	        }
  ```

- **L227–228** · `while` · 2 行 · 嵌套0 · 函数 `parse_plain_number`

  ```c
    227	    while (end && *end && hpe_is_space(*end))
    228	        end++;
  ```

- **L261–264** · `for` · 4 行 · 嵌套0 · 函数 `set_sides`

  ```c
    261	    for (i = 0; i < 4; i++) {
    262	        const char *v = parts[i < n ? i : n - 1];
    263	        vals[i] = hpe_len_parse(v);
    264	    }
  ```

- **L276–282** · `for` · 7 行 · 嵌套0 · 函数 `set_sides`

  ```c
    276	    for (i = 0; i < 4; i++) {
    277	        if (is_margin)
    278	            d->margin[i] = vals[i];
    279	        else
    280	            d->padding[i] = vals[i];
    281	        d->set |= bits[is_margin ? 0 : 1][i];
    282	    }
  ```

- **L318–319** · `while` · 2 行 · 嵌套0 · 函数 `parse_float_token`

  ```c
    318	    while (*end && hpe_is_space(*end))
    319	        end++;
  ```

- **L354–365** · `for` · 12 行 · 嵌套0 · 函数 `split_top_level`

  ```c
    354	    for (q = body; *q; q++) {
    355	        if (*q == '(')
    356	            depth++;
    357	        else if (*q == ')')
    358	            depth--;
    359	        else if (*q == ',' && depth == 0) {
    360	            *q = '\0';
    361	            if (nseg < max)
    362	                seg[nseg++] = start;
    363	            start = q + 1;
    364	        }
    365	    }
  ```

- **L442–443** · `while` · 2 行 · 嵌套0 · 函数 `parse_gradient_stop`

  ```c
    442	    while (*sp && !hpe_is_space(*sp))
    443	        sp++;
  ```

- **L470–473** · `for` · 4 行 · 嵌套0 · 函数 `distribute_gradient_stops`

  ```c
    470	    for (i = 1; i < count - 1; i++) {
    471	        if (bg->stops[i].pos < 0.0f)
    472	            bg->stops[i].pos = (float)i / (float)(count - 1);
    473	    }
  ```

- **L506–525** · `for` · 20 行 · 嵌套0 · 函数 `collect_gradient_stops`

  ```c
    506	    for (i = 0; i < nseg; i++) {
    507	        char *tok = hpe_trim(seg[i]);
    508	        HpeColor c = {0};
    509	        float pos = 0;
    510	        if (!*tok)
    511	            continue;
    512	        if (count == 0 && !parse_gradient_stop(tok, &c, &pos)) {
    513	            if (pre && pcap)
    514	                snprintf(pre, pcap, "%s", tok);
    515	            gradient_direction(tok, angle);
    516	            continue;
    517	        }
    518	        if (!parse_gradient_stop(tok, &c, &pos))
    519	            continue;
    520	        if (count < HPE_MAX_GRADIENT_STOPS) {
    521	            bg->stops[count].color = c;
    522	            bg->stops[count].pos = pos;
    523	            count++;
    524	        }
    525	    }
  ```

- **L554–555** · `while` · 2 行 · 嵌套0 · 函数 `parse_linear_gradient`

  ```c
    554	    while (*value && hpe_is_space(*value))
    555	        value++;
  ```

- **L653–654** · `while` · 2 行 · 嵌套0 · 函数 `parse_radial_gradient`

  ```c
    653	    while (*value && hpe_is_space(*value))
    654	        value++;
  ```

- **L727–728** · `while` · 2 行 · 嵌套0 · 函数 `parse_conic_gradient`

  ```c
    727	    while (*value && hpe_is_space(*value))
    728	        value++;
  ```

- **L781–790** · `for` · 10 行 · 嵌套0 · 函数 `parse_shadow`

  ```c
    781	    for (i = 0; i < n; i++) {
    782	        HpeColor cc = {0};
    783	        float v = 0;
    784	        if (hpe_color_parse(parts[i], &cc)) {
    785	            c = cc;
    786	            got_color = 1;
    787	        } else if (parse_float_token(parts[i], &v) && nnums < 4) {
    788	            nums[nnums++] = v;
    789	        }
    790	    }
  ```

- **L911–917** · `for` · 7 行 · 嵌套0 · 函数 `apply_transform_fn`

  ```c
    911	        for (i = 0; i < 6 && tok; i++) {
    912	            char *next = strchr(tok, ',');
    913	            if (next)
    914	                *next = '\0';
    915	            parse_float_token(hpe_trim(tok), &mv[i]);
    916	            tok = next ? next + 1 : NULL;
    917	        }
  ```

- **L969–999** · `while` · 31 行 · 嵌套0 · 函数 `parse_transform` ⚠ 长体31行

  ```c
    969	    while (*p) {
    970	        const char *lp = NULL;
    971	        const char *rp = NULL;
    972	        char fn[32] = {0};
    973	        size_t flen = 0;
    974	        size_t i = 0;
    975	
    976	        while (*p && (hpe_is_space(*p) || *p == ','))
    977	            p++;
    978	        if (!*p)
    979	            break;
    980	        lp = strchr(p, '(');
    981	        if (!lp)
    982	            break;
    983	        rp = strchr(lp, ')');
    984	        if (!rp)
    985	            break;
    986	        flen = (size_t)(lp - p);
    987	        if (flen >= sizeof(fn))
    988	            flen = sizeof(fn) - 1;
    989	        memcpy(fn, p, flen);
    990	        fn[flen] = '\0';
    991	        for (i = 0; fn[i]; i++)
    992	            fn[i] = (char)hpe_ascii_lower((unsigned char)fn[i]);
    993	        {
    994	            char *body = hpe_strndup(lp + 1, (size_t)(rp - lp - 1));
    995	            apply_transform_fn(fn, body, &acc);
    996	            hpe_free(body);
    997	        }
    998	        p = rp + 1;
    999	    }
  ```

- **L976–977** · `while` · 2 行 · 嵌套1 · 函数 `parse_transform`

  ```c
    976	        while (*p && (hpe_is_space(*p) || *p == ','))
    977	            p++;
  ```

- **L991–992** · `for` · 2 行 · 嵌套1 · 函数 `parse_transform`

  ```c
    991	        for (i = 0; fn[i]; i++)
    992	            fn[i] = (char)hpe_ascii_lower((unsigned char)fn[i]);
  ```

- **L1030–1033** · `for` · 4 行 · 嵌套0 · 函数 `last_color_token`

  ```c
   1030	    for (i = n - 1; i >= 0; i--) {
   1031	        if (hpe_color_parse(parts[i], out))
   1032	            return 1;
   1033	    }
  ```

- **L1058–1061** · `for` · 4 行 · 嵌套0 · 函数 `expand_border_colors`

  ```c
   1058	    for (i = 0; i < 4; i++) {
   1059	        d->border_colors[i] = vals[pick[i]];
   1060	        d->set2 |= HPE_PROP2_BORDER_TOP_COLOR << i;
   1061	    }
  ```

- **L1086–1087** · `for` · 2 行 · 嵌套0 · 函数 `set_border_width`

  ```c
   1086	        for (k = 0; k < 4; k++)
   1087	            d->border_w[k] = w;
  ```

- **L1138–1139** · `for` · 2 行 · 嵌套0 · 函数 `normalize_family_name`

  ```c
   1138	    for (j = 0; name[j]; j++)
   1139	        name[j] = (char)hpe_ascii_lower((unsigned char)name[j]);
  ```

- **L1460–1463** · `for` · 4 行 · 嵌套0 · 函数 `apply_border_color`

  ```c
   1460	    for (i = 0; i < n; i++) {
   1461	        if (hpe_color_parse(parts[i], &vals[got]))
   1462	            got++;
   1463	    }
  ```

- **L1489–1518** · `for` · 30 行 · 嵌套0 · 函数 `apply_border_side`

  ```c
   1489	    for (i = 0; i < n; i++) {
   1490	        HpeColor c = {0};
   1491	        HpeLength len = {0};
   1492	
   1493	        if (!strcmp(parts[i], "none")) {
   1494	            /* `border: none` / `border-top: none` -> zero width on that side */
   1495	            set_border_width(d, 0.0f, side, side_bit);
   1496	            continue;
   1497	        }
   1498	        if (!strcmp(parts[i], "solid") || !strcmp(parts[i], "dashed") ||
   1499	            !strcmp(parts[i], "dotted") || !strcmp(parts[i], "double"))
   1500	            continue;
   1501	        if (hpe_color_parse(parts[i], &c)) {
   1502	            if (side >= 0) {
   1503	                /* a side shorthand sets only that side */
   1504	                d->border_colors[side] = c;
   1505	                d->set2 |= HPE_PROP2_BORDER_TOP_COLOR << side;
   1506	            } else {
   1507	                int k;
   1508	                d->border_color = c;
   1509	                for (k = 0; k < 4; k++)
   1510	                    d->border_colors[k] = c;
   1511	                d->set |= HPE_PROP_BORDER_COLOR;
   1512	            }
   1513	            continue;
   1514	        }
   1515	        len = hpe_len_parse(parts[i]);
   1516	        if (len.unit == HPE_LEN_PX)
   1517	            set_border_width(d, len.value, side, side_bit);
   1518	    }
  ```

- **L1509–1510** · `for` · 2 行 · 嵌套1 · 函数 `apply_border_side`

  ```c
   1509	                for (k = 0; k < 4; k++)
   1510	                    d->border_colors[k] = c;
  ```

- **L1575–1576** · `for` · 2 行 · 嵌套0 · 函数 `apply_inset`

  ```c
   1575	    for (i = 0; i < n && i < 4; i++)
   1576	        vals[i] = hpe_len_parse(parts[i]);
  ```

- **L1587–1590** · `for` · 4 行 · 嵌套0 · 函数 `apply_inset`

  ```c
   1587	    for (i = 0; i < 4; i++) {
   1588	        d->inset[i] = vals[i];
   1589	        d->set |= HPE_PROP_INSET_TOP << i;
   1590	    }
  ```

- **L1756–1771** · `while` · 16 行 · 嵌套0 · 函数 `apply_flex_grow`

  ```c
   1756	    while ((tok = strtok(sp, " \t")) != NULL && n < 3) {
   1757	        HpeLength len = {0};
   1758	        sp = NULL;
   1759	        len = hpe_len_parse(tok);
   1760	        if (n == 0) {
   1761	            d->flex_grow = (len.unit == HPE_LEN_PX || len.unit == HPE_LEN_PCT) ? len.value : 0.0f;
   1762	            d->set |= HPE_PROP_FLEX_GROW;
   1763	        } else if (n == 1 && (len.unit == HPE_LEN_PX || len.unit == HPE_LEN_PCT)) {
   1764	            d->flex_shrink = len.value;
   1765	            d->set2 |= HPE_PROP2_FLEX_SHRINK;
   1766	        } else {
   1767	            d->flex_basis = hpe_len_parse(tok);
   1768	            d->set2 |= HPE_PROP2_FLEX_BASIS;
   1769	        }
   1770	        n++;
   1771	    }
  ```

- **L1948–1976** · `while` · 29 行 · 嵌套0 · 函数 `apply_font_family`

  ```c
   1948	    while (*p) {
   1949	        char name[128] = {0};
   1950	        char *q = strchr(p, ',');
   1951	        char *t = NULL;
   1952	        size_t tl = 0;
   1953	        HpeFontFamily got = {0};
   1954	
   1955	        if (q)
   1956	            *q = '\0';
   1957	        t = hpe_trim(p);
   1958	        tl = strlen(t);
   1959	        if (tl >= sizeof(name))
   1960	            tl = sizeof(name) - 1;
   1961	        memcpy(name, t, tl);
   1962	        name[tl] = '\0';
   1963	        normalize_family_name(name);
   1964	        got = classify_font_family(name);
   1965	        if (got != HPE_FONT_DEFAULT)
   1966	            fam = got;
   1967	        if (q) {
   1968	            p = q + 1;
   1969	            if (fam != HPE_FONT_DEFAULT)
   1970	                break;
   1971	        } else {
   1972	            if (fam == HPE_FONT_DEFAULT)
   1973	                fam = HPE_FONT_SANS;
   1974	            break;
   1975	        }
   1976	    }
  ```

- **L2308–2317** · `for` · 10 行 · 嵌套0 · 函数 `apply_text_decoration`

  ```c
   2308	    for (i = 0; i < n; i++) {
   2309	        if (!strcmp(parts[i], "underline"))
   2310	            dec = (HpeTextDecoration)(dec | HPE_TD_UNDERLINE);
   2311	        else if (!strcmp(parts[i], "overline"))
   2312	            dec = (HpeTextDecoration)(dec | HPE_TD_OVERLINE);
   2313	        else if (!strcmp(parts[i], "line-through"))
   2314	            dec = (HpeTextDecoration)(dec | HPE_TD_LINE_THROUGH);
   2315	        else if (!strcmp(parts[i], "none"))
   2316	            dec = HPE_TD_NONE;
   2317	    }
  ```

- **L2395–2418** · `for` · 24 行 · 嵌套0 · 函数 `apply_list_style`

  ```c
   2395	    for (i = 0; i < n; i++) {
   2396	        if (!strcmp(parts[i], "circle")) {
   2397	            d->list_style_type = HPE_LIST_CIRCLE;
   2398	            d->set2 |= HPE_PROP2_LIST_STYLE_TYPE;
   2399	        } else if (!strcmp(parts[i], "square")) {
   2400	            d->list_style_type = HPE_LIST_SQUARE;
   2401	            d->set2 |= HPE_PROP2_LIST_STYLE_TYPE;
   2402	        } else if (!strcmp(parts[i], "disc")) {
   2403	            d->list_style_type = HPE_LIST_DISC;
   2404	            d->set2 |= HPE_PROP2_LIST_STYLE_TYPE;
   2405	        } else if (!strcmp(parts[i], "decimal")) {
   2406	            d->list_style_type = HPE_LIST_DECIMAL;
   2407	            d->set2 |= HPE_PROP2_LIST_STYLE_TYPE;
   2408	        } else if (!strcmp(parts[i], "none")) {
   2409	            d->list_style_type = HPE_LIST_NONE;
   2410	            d->set2 |= HPE_PROP2_LIST_STYLE_TYPE;
   2411	        } else if (!strcmp(parts[i], "inside")) {
   2412	            d->list_style_position = HPE_LIST_INSIDE;
   2413	            d->set2 |= HPE_PROP2_LIST_STYLE_POSITION;
   2414	        } else if (!strcmp(parts[i], "outside")) {
   2415	            d->list_style_position = HPE_LIST_OUTSIDE;
   2416	            d->set2 |= HPE_PROP2_LIST_STYLE_POSITION;
   2417	        }
   2418	    }
  ```

- **L2461–2462** · `while` · 2 行 · 嵌套0 · 函数 `parse_bg_url`

  ```c
   2461	    while (*value && hpe_is_space(*value))
   2462	        value++;
  ```

- **L2470–2471** · `while` · 2 行 · 嵌套0 · 函数 `parse_bg_url`

  ```c
   2470	    while (lp < rp && hpe_is_space(*lp))
   2471	        lp++;
  ```

- **L2472–2473** · `while` · 2 行 · 嵌套0 · 函数 `parse_bg_url`

  ```c
   2472	    while (rp > lp && hpe_is_space(rp[-1]))
   2473	        rp--;
  ```

- **L2551–2552** · `while` · 2 行 · 嵌套0 · 函数 `bg_token_is_image`

  ```c
   2551	        while (*end && hpe_is_space(*end))
   2552	            end++;
  ```

- **L2582–2587** · `for` · 6 行 · 嵌套0 · 函数 `bg_value_is_image_list`

  ```c
   2582	    for (i = 0; i < n; i++) {
   2583	        if (bg_token_is_image(hpe_trim(seg[i])))
   2584	            continue;
   2585	        ok = 0;
   2586	        break;
   2587	    }
  ```

- **L2651–2668** · `for` · 18 行 · 嵌套0 · 函数 `apply_background_image`

  ```c
   2651	    for (i = 0; i < n; i++) {
   2652	        HpeGradGeom g = {0};
   2653	        memset(&g, 0, sizeof(g)); /* a url()/none component writes no geometry */
   2654	        if (i == 0) {
   2655	            if (!parse_bg_image_token(hpe_trim(seg[i]), &tmp.background_image, &g))
   2656	                goto fail;
   2657	            bg_geom_store(&tmp, g);
   2658	        } else {
   2659	            HpeBgLayer *lay = &tmp.bg_layers[i - 1];
   2660	            memset(lay, 0, sizeof(*lay));
   2661	            if (!parse_bg_image_token(hpe_trim(seg[i]), &lay->image, &g))
   2662	                goto fail;
   2663	            bg_geom_store_layer(lay, g);
   2664	            lay->pos.size_auto = 1;
   2665	            lay->repeat = HPE_BG_REPEAT_REPEAT;
   2666	            tmp.bg_layer_count = i;
   2667	        }
   2668	    }
  ```

- **L2694–2714** · `while` · 21 行 · 嵌套0 · 函数 `apply_background_repeat`

  ```c
   2694	        while (sp && *sp && n < 2) {
   2695	            char *tok = NULL;
   2696	            while (*sp == ' ' || *sp == '\t')
   2697	                sp++;
   2698	            if (!*sp)
   2699	                break;
   2700	            tok = sp;
   2701	            while (*sp && *sp != ' ' && *sp != '\t')
   2702	                sp++;
   2703	            if (*sp)
   2704	                *sp++ = '\0';
   2705	            if (hpe_str_ieq(tok, "no-repeat"))
   2706	                d->bg_repeat = HPE_BG_REPEAT_NO_REPEAT;
   2707	            else if (hpe_str_ieq(tok, "repeat-x"))
   2708	                d->bg_repeat = HPE_BG_REPEAT_X;
   2709	            else if (hpe_str_ieq(tok, "repeat-y"))
   2710	                d->bg_repeat = HPE_BG_REPEAT_Y;
   2711	            else if (hpe_str_ieq(tok, "repeat"))
   2712	                d->bg_repeat = HPE_BG_REPEAT_REPEAT;
   2713	            n++;
   2714	        }
  ```

- **L2696–2697** · `while` · 2 行 · 嵌套1 · 函数 `apply_background_repeat`

  ```c
   2696	            while (*sp == ' ' || *sp == '\t')
   2697	                sp++;
  ```

- **L2701–2702** · `while` · 2 行 · 嵌套1 · 函数 `apply_background_repeat`

  ```c
   2701	            while (*sp && *sp != ' ' && *sp != '\t')
   2702	                sp++;
  ```

- **L2939–2952** · `while` · 14 行 · 嵌套0 · 函数 `content_parse_string`

  ```c
   2939	    while (*p && *p != quote && *n < HPE_CONTENT_MAX - 1) {
   2940	        if (*p == '\\' && p[1]) {
   2941	            p++;
   2942	            if (*p == 'n')
   2943	                d->content[(*n)++] = '\n';
   2944	            else if (*p == 't')
   2945	                d->content[(*n)++] = '\t';
   2946	            else
   2947	                d->content[(*n)++] = *p;
   2948	            p++;
   2949	        } else {
   2950	            d->content[(*n)++] = *p++;
   2951	        }
   2952	    }
  ```

- **L3009–3034** · `while` · 26 行 · 嵌套0 · 函数 `apply_content`

  ```c
   3009	    while (*p && n < HPE_CONTENT_MAX - 1) {
   3010	        while (*p == ' ' || *p == '\t')
   3011	            p++;
   3012	        if (!*p)
   3013	            break;
   3014	        if (*p == '"' || *p == '\'') {
   3015	            p = content_parse_string(d, p, &n);
   3016	        } else if (!strncmp(p, "attr(", 5)) {
   3017	            p = content_parse_attr(d, p);
   3018	            if (!p)
   3019	                break;
   3020	        } else if (!strncmp(p, "counter(", 8)) {
   3021	            const char *close = strchr(p + 8, ')');
   3022	            p = close ? close + 1 : p + 8;
   3023	        } else if (!strncmp(p, "open-quote", 10)) {
   3024	            d->content[n++] = '"';
   3025	            p += 10;
   3026	        } else if (!strncmp(p, "close-quote", 11)) {
   3027	            d->content[n++] = '"';
   3028	            p += 11;
   3029	        } else {
   3030	            break;
   3031	        }
   3032	        while (*p == ' ' || *p == '\t')
   3033	            p++;
   3034	    }
  ```

- **L3010–3011** · `while` · 2 行 · 嵌套1 · 函数 `apply_content`

  ```c
   3010	        while (*p == ' ' || *p == '\t')
   3011	            p++;
  ```

- **L3032–3033** · `while` · 2 行 · 嵌套1 · 函数 `apply_content`

  ```c
   3032	        while (*p == ' ' || *p == '\t')
   3033	            p++;
  ```

- **L3057–3068** · `while` · 12 行 · 嵌套0 · 函数 `apply_flex_wrap`

  ```c
   3057	        while ((w = strtok(sp, " \t")) != NULL) {
   3058	            sp = NULL;
   3059	            if (hpe_str_ieq(w, "wrap"))
   3060	                d->flex_wrap = 1;
   3061	            else if (hpe_str_ieq(w, "wrap-reverse"))
   3062	                d->flex_wrap = 2;
   3063	            else if (hpe_str_ieq(w, "nowrap"))
   3064	                d->flex_wrap = 0;
   3065	            else if (hpe_str_ieq(w, "row") || hpe_str_ieq(w, "row-reverse") ||
   3066	                     hpe_str_ieq(w, "column") || hpe_str_ieq(w, "column-reverse"))
   3067	                apply_flex_direction(d, w);
   3068	        }
  ```

- **L3136–3164** · `while` · 29 行 · 嵌套0 · 函数 `apply_background_position`

  ```c
   3136	    while ((tok = strtok(sp, " \t,")) != NULL && n < 2) {
   3137	        float v = 0.0f;
   3138	        int is_pct = 0;
   3139	        sp = NULL;
   3140	        if (hpe_str_ieq(tok, "left"))
   3141	            v = 0.0f, is_pct = 1;
   3142	        else if (hpe_str_ieq(tok, "right"))
   3143	            v = 100.0f, is_pct = 1;
   3144	        else if (hpe_str_ieq(tok, "top"))
   3145	            v = 0.0f, is_pct = 1;
   3146	        else if (hpe_str_ieq(tok, "bottom"))
   3147	            v = 100.0f, is_pct = 1;
   3148	        else if (hpe_str_ieq(tok, "center"))
   3149	            v = 50.0f, is_pct = 1;
   3150	        else {
   3151	            size_t ln = strlen(tok);
   3152	            if (ln && tok[ln - 1] == '%') {
   3153	                v = (float)atof(tok);
   3154	                is_pct = 1;
   3155	            } else {
   3156	                v = (float)atof(tok);
   3157	            }
   3158	        }
   3159	        if (n == 0)
   3160	            d->bg_pos.x = v, d->bg_pos.x_pct = is_pct;
   3161	        else
   3162	            d->bg_pos.y = v, d->bg_pos.y_pct = is_pct;
   3163	        n++;
   3164	    }
  ```

- **L3197–3216** · `while` · 20 行 · 嵌套0 · 函数 `apply_background_size`

  ```c
   3197	    while ((tok = strtok(sp, " \t,")) != NULL && n < 2) {
   3198	        sp = NULL;
   3199	        if (hpe_str_ieq(tok, "auto")) {
   3200	            if (n == 0)
   3201	                d->bg_pos.size_auto = 1;
   3202	        } else if (hpe_str_ieq(tok, "cover")) {
   3203	            d->bg_pos.size_cover = 1;
   3204	        } else if (hpe_str_ieq(tok, "contain")) {
   3205	            d->bg_pos.size_contain = 1;
   3206	        } else {
   3207	            size_t ln = strlen(tok);
   3208	            int is_pct = (ln && tok[ln - 1] == '%');
   3209	            float v = (float)atof(tok);
   3210	            if (n == 0)
   3211	                d->bg_pos.size_x = v, d->bg_pos.sx_pct = is_pct;
   3212	            else
   3213	                d->bg_pos.size_y = v, d->bg_pos.sy_pct = is_pct;
   3214	        }
   3215	        n++;
   3216	    }
  ```

- **L3271–3272** · `for` · 2 行 · 嵌套0 · 函数 `grid_expand_repeat`

  ```c
   3271	        for (q = open; q < comma && *q >= '0' && *q <= '9'; q++)
   3272	            times = times * 10 + (*q - '0');
  ```

- **L3280–3294** · `for` · 15 行 · 嵌套0 · 函数 `grid_expand_repeat`

  ```c
   3280	        for (rep = 0; rep < times && spec->count < HPE_GRID_MAX_TRACKS; rep++) {
   3281	            const char *ip = in;
   3282	            while (ip < close) {
   3283	                const char *ts = NULL;
   3284	                size_t tl = 0;
   3285	                while (ip < close && (*ip == ' ' || *ip == '\t'))
   3286	                    ip++;
   3287	                ts = ip;
   3288	                while (ip < close && *ip != ' ' && *ip != '\t')
   3289	                    ip++;
   3290	                tl = (size_t)(ip - ts);
   3291	                if (tl)
   3292	                    grid_push_track(spec, ts, tl);
   3293	            }
   3294	        }
  ```

- **L3282–3293** · `while` · 12 行 · 嵌套1 · 函数 `grid_expand_repeat`

  ```c
   3282	            while (ip < close) {
   3283	                const char *ts = NULL;
   3284	                size_t tl = 0;
   3285	                while (ip < close && (*ip == ' ' || *ip == '\t'))
   3286	                    ip++;
   3287	                ts = ip;
   3288	                while (ip < close && *ip != ' ' && *ip != '\t')
   3289	                    ip++;
   3290	                tl = (size_t)(ip - ts);
   3291	                if (tl)
   3292	                    grid_push_track(spec, ts, tl);
   3293	            }
  ```

- **L3285–3286** · `while` · 2 行 · 嵌套2 · 函数 `grid_expand_repeat` ⚠ 嵌套2层

  ```c
   3285	                while (ip < close && (*ip == ' ' || *ip == '\t'))
   3286	                    ip++;
  ```

- **L3288–3289** · `while` · 2 行 · 嵌套2 · 函数 `grid_expand_repeat` ⚠ 嵌套2层

  ```c
   3288	                while (ip < close && *ip != ' ' && *ip != '\t')
   3289	                    ip++;
  ```

- **L3313–3337** · `while` · 25 行 · 嵌套0 · 函数 `parse_grid_tracks`

  ```c
   3313	    while (*p) {
   3314	        const char *tok = NULL;
   3315	        size_t ln = 0;
   3316	        while (*p == ' ' || *p == '\t' || *p == ',')
   3317	            p++;
   3318	        if (!*p)
   3319	            break;
   3320	        if (!strncmp(p, "none", 4) && !(p[4] && (p[4] == '-' || (p[4] >= 'a' && p[4] <= 'z')))) {
   3321	            p += 4;
   3322	            continue;
   3323	        }
   3324	        /* `repeat(N, <track list>)`: expand the inner list N times */
   3325	        if (!strncmp(p, "repeat(", 7)) {
   3326	            const char *next = grid_expand_repeat(p, spec);
   3327	            if (next) {
   3328	                p = next;
   3329	                continue;
   3330	            }
   3331	        }
   3332	        tok = p;
   3333	        while (*p && *p != ' ' && *p != '\t')
   3334	            p++;
   3335	        ln = (size_t)(p - tok);
   3336	        grid_push_track(spec, tok, ln);
   3337	    }
  ```

- **L3316–3317** · `while` · 2 行 · 嵌套1 · 函数 `parse_grid_tracks`

  ```c
   3316	        while (*p == ' ' || *p == '\t' || *p == ',')
   3317	            p++;
  ```

- **L3333–3334** · `while` · 2 行 · 嵌套1 · 函数 `parse_grid_tracks`

  ```c
   3333	        while (*p && *p != ' ' && *p != '\t')
   3334	            p++;
  ```

- **L3434–3444** · `while` · 11 行 · 嵌套0 · 函数 `apply_grid_line`

  ```c
   3434	    while (n < 2 && (tok = strtok(sp, " /")) != NULL) {
   3435	        sp = NULL;
   3436	        if (hpe_str_ieq(tok, "span")) {
   3437	            /* the next token is the span length */
   3438	            char *num = strtok(NULL, " /");
   3439	            int k = num ? atoi(num) : 1;
   3440	            vals[n++] = k > 0 ? -k : -1;
   3441	            continue;
   3442	        }
   3443	        vals[n++] = parse_grid_line(tok);
   3444	    }
  ```

- **L3598–3599** · `while` · 2 行 · 嵌套0 · 函数 `apply_scrollbar_width`

  ```c
   3598	    while (*value == ' ' || *value == '\t')
   3599	        value++;
  ```

- **L3601–3602** · `while` · 2 行 · 嵌套0 · 函数 `apply_scrollbar_width`

  ```c
   3601	    while (n > 0 && (value[n - 1] == ' ' || value[n - 1] == '\t' || value[n - 1] == ';'))
   3602	        n--;
  ```

- **L3692–3709** · `for` · 18 行 · 嵌套0 · 函数 `apply_contain`

  ```c
   3692	    for (i = 0; i < n; i++) {
   3693	        if (hpe_str_ieq(tok[i], "none")) {
   3694	            flags = 0;
   3695	            break;
   3696	        } else if (hpe_str_ieq(tok[i], "strict")) {
   3697	            flags |= HPE_CONTAIN_SIZE | HPE_CONTAIN_LAYOUT | HPE_CONTAIN_PAINT | HPE_CONTAIN_STYLE;
   3698	        } else if (hpe_str_ieq(tok[i], "content")) {
   3699	            flags |= HPE_CONTAIN_LAYOUT | HPE_CONTAIN_PAINT | HPE_CONTAIN_STYLE;
   3700	        } else if (hpe_str_ieq(tok[i], "size")) {
   3701	            flags |= HPE_CONTAIN_SIZE;
   3702	        } else if (hpe_str_ieq(tok[i], "layout")) {
   3703	            flags |= HPE_CONTAIN_LAYOUT;
   3704	        } else if (hpe_str_ieq(tok[i], "paint")) {
   3705	            flags |= HPE_CONTAIN_PAINT;
   3706	        } else if (hpe_str_ieq(tok[i], "style")) {
   3707	            flags |= HPE_CONTAIN_STYLE;
   3708	        }
   3709	    }
  ```

- **L3756–3759** · `for` · 4 行 · 嵌套0 · 函数 `apply_will_change`

  ```c
   3756	    for (k = 0; buf[k]; k++) {
   3757	        if (buf[k] == ',') /* the value is a comma list, not a space list */
   3758	            buf[k] = ' ';
   3759	    }
  ```

- **L3761–3770** · `for` · 10 行 · 嵌套0 · 函数 `apply_will_change`

  ```c
   3761	    for (i = 0; i < n; i++) {
   3762	        if (hpe_str_ieq(tok[i], "transform"))
   3763	            flags |= HPE_WILL_TRANSFORM;
   3764	        else if (hpe_str_ieq(tok[i], "opacity"))
   3765	            flags |= HPE_WILL_OPACITY;
   3766	        else if (hpe_str_ieq(tok[i], "scroll-position"))
   3767	            flags |= HPE_WILL_SCROLL_POSITION;
   3768	        else if (hpe_str_ieq(tok[i], "contents"))
   3769	            flags |= HPE_WILL_CONTENTS;
   3770	    }
  ```

- **L3925–3926** · `for` · 2 行 · 嵌套0 · 函数 `apply_property`

  ```c
   3925	    for (i = 0; lprop[i]; i++)
   3926	        lprop[i] = (char)hpe_ascii_lower((unsigned char)lprop[i]);
  ```

- **L3933–3941** · `for` · 9 行 · 嵌套0 · 函数 `apply_property`

  ```c
   3933	    for (i = 0; i < sizeof(k_prop_table) / sizeof(k_prop_table[0]); i++) {
   3934	        if (!strcmp(lprop, k_prop_table[i].name)) {
   3935	            if (k_prop_table[i].fn)
   3936	                k_prop_table[i].fn(d, value);
   3937	            else
   3938	                apply_anim_longhand(d, lprop, value);
   3939	            return;
   3940	        }
   3941	    }
  ```

- **L3969–3970** · `while` · 2 行 · 嵌套0 · 函数 `strip_important`

  ```c
   3969	    while (len > 0 && hpe_is_space(buf[len - 1]))
   3970	        buf[--len] = '\0';
  ```

- **L4008–4026** · `while` · 19 行 · 嵌套0 · 函数 `decl_strip_comments`

  ```c
   4008	    while (*p) {
   4009	        if (quote) {
   4010	            if (*p == quote)
   4011	                quote = 0;
   4012	        } else if (*p == '"' || *p == '\'') {
   4013	            quote = *p;
   4014	        } else if (p[0] == '/' && p[1] == '*') {
   4015	            while (*p && !(p[0] == '*' && p[1] == '/')) {
   4016	                *p = ' ';
   4017	                p++;
   4018	            }
   4019	            if (*p) {
   4020	                *p++ = ' ';
   4021	                *p = ' ';
   4022	            }
   4023	            continue;
   4024	        }
   4025	        p++;
   4026	    }
  ```

- **L4015–4018** · `while` · 4 行 · 嵌套1 · 函数 `decl_strip_comments`

  ```c
   4015	            while (*p && !(p[0] == '*' && p[1] == '/')) {
   4016	                *p = ' ';
   4017	                p++;
   4018	            }
  ```

- **L4037–4039** · `for` · 3 行 · 嵌套0 · 函数 `custom_find`

  ```c
   4037	    for (i = 0; i < style->custom_count; i++)
   4038	        if (!strcmp(style->custom[i].name, name))
   4039	            return i;
  ```

- **L4072–4077** · `for` · 6 行 · 嵌套0 · 函数 `merge_custom`

  ```c
   4072	    for (i = 0; i < src->custom_count; i++) {
   4073	        const HpeCustomProp *p = &src->custom[i];
   4074	        if (important_only && !p->important)
   4075	            continue;
   4076	        custom_set(dst, p->name, p->value, p->important, 1);
   4077	    }
  ```

- **L4080–4091** · `for` · 12 行 · 嵌套0 · 函数 `merge_custom`

  ```c
   4080	    for (i = 0; i < src->var_count; i++) {
   4081	        int j = 0;
   4082	        if (dst->var_count >= HPE_VAR_DECL_MAX)
   4083	            break;
   4084	        for (j = 0; j < dst->var_count; j++)
   4085	            if (!strcmp(dst->vars[j].prop, src->vars[i].prop))
   4086	                break;
   4087	        if (j < dst->var_count)
   4088	            dst->vars[j] = src->vars[i];
   4089	        else
   4090	            dst->vars[dst->var_count++] = src->vars[i];
   4091	    }
  ```

- **L4084–4086** · `for` · 3 行 · 嵌套1 · 函数 `merge_custom`

  ```c
   4084	        for (j = 0; j < dst->var_count; j++)
   4085	            if (!strcmp(dst->vars[j].prop, src->vars[i].prop))
   4086	                break;
  ```

- **L4122–4124** · `for` · 3 行 · 嵌套0 · 函数 `parse_decl_apply`

  ```c
   4122	        for (i = 0; i < decl->var_count; i++)
   4123	            if (!strcmp(decl->vars[i].prop, prop))
   4124	                break;
  ```

- **L4166–4185** · `while` · 20 行 · 嵌套0 · 函数 `hpe_css_parse_declarations`

  ```c
   4166	    while (*p) {
   4167	        char *decl_end = p;
   4168	        char *colon = NULL;
   4169	        char saved = 0;
   4170	
   4171	        while (*decl_end && *decl_end != ';')
   4172	            decl_end++;
   4173	        saved = *decl_end;
   4174	        *decl_end = '\0';
   4175	        colon = strchr(p, ':');
   4176	        if (colon) {
   4177	            *colon = '\0';
   4178	            parse_decl_apply(decl, hpe_trim(p), hpe_trim(colon + 1), vbuf, sizeof(vbuf));
   4179	        }
   4180	        *decl_end = saved;
   4181	        if (*decl_end == ';')
   4182	            p = decl_end + 1;
   4183	        else
   4184	            break;
   4185	    }
  ```

- **L4171–4172** · `while` · 2 行 · 嵌套1 · 函数 `hpe_css_parse_declarations`

  ```c
   4171	        while (*decl_end && *decl_end != ';')
   4172	            decl_end++;
  ```

- **L4228–4229** · `while` · 2 行 · 嵌套0 · 函数 `read_ident`

  ```c
   4228	    while (p < end && is_ident_char(*p))
   4229	        p++;
  ```

- **L4284–4289** · `for` · 6 行 · 嵌套0 · 函数 `nested_sel_lists_free`

  ```c
   4284	    for (i = 0; i < c->not_count; i++) {
   4285	        for (j = 0; j < c->not_list[i].count; j++)
   4286	            compound_free(&c->not_list[i].parts[j]);
   4287	        if (c->not_list[i].parts)
   4288	            hpe_free(c->not_list[i].parts);
   4289	    }
  ```

- **L4285–4286** · `for` · 2 行 · 嵌套1 · 函数 `nested_sel_lists_free`

  ```c
   4285	        for (j = 0; j < c->not_list[i].count; j++)
   4286	            compound_free(&c->not_list[i].parts[j]);
  ```

- **L4290–4295** · `for` · 6 行 · 嵌套0 · 函数 `nested_sel_lists_free`

  ```c
   4290	    for (i = 0; i < c->is_count; i++) {
   4291	        for (j = 0; j < c->is_list[i].count; j++)
   4292	            compound_free(&c->is_list[i].parts[j]);
   4293	        if (c->is_list[i].parts)
   4294	            hpe_free(c->is_list[i].parts);
   4295	    }
  ```

- **L4291–4292** · `for` · 2 行 · 嵌套1 · 函数 `nested_sel_lists_free`

  ```c
   4291	        for (j = 0; j < c->is_list[i].count; j++)
   4292	            compound_free(&c->is_list[i].parts[j]);
  ```

- **L4315–4316** · `for` · 2 行 · 嵌套0 · 函数 `compound_free`

  ```c
   4315	    for (i = 0; i < c->class_count; i++)
   4316	        hpe_free(c->classes[i]);
  ```

- **L4319–4326** · `for` · 8 行 · 嵌套0 · 函数 `compound_free`

  ```c
   4319	    for (i = 0; i < c->attr_count; i++) {
   4320	        if (c->attrs[i].name)
   4321	            hpe_free(c->attrs[i].name);
   4322	        if (c->attrs[i].op)
   4323	            hpe_free(c->attrs[i].op);
   4324	        if (c->attrs[i].value)
   4325	            hpe_free(c->attrs[i].value);
   4326	    }
  ```

- **L4405–4406** · `while` · 2 行 · 嵌套0 · 函数 `nth_parse_b`

  ```c
   4405	    while (*q && hpe_is_space(*q))
   4406	        q++;
  ```

- **L4407–4408** · `while` · 2 行 · 嵌套0 · 函数 `nth_parse_b`

  ```c
   4407	    while (css_is_digit(*q))
   4408	        v = v * 10 + (*q++ - '0');
  ```

- **L4439–4440** · `while` · 2 行 · 嵌套0 · 函数 `nth_parse_head`

  ```c
   4439	        while (css_is_digit(*q))
   4440	            v = v * 10 + (*q++ - '0');
  ```

- **L4481–4482** · `while` · 2 行 · 嵌套0 · 函数 `parse_nth_arg`

  ```c
   4481	    while (close < end && *close != ')')
   4482	        close++;
  ```

- **L4491–4492** · `while` · 2 行 · 嵌套0 · 函数 `parse_nth_arg`

  ```c
   4491	    while (*q && hpe_is_space(*q))
   4492	        q++;
  ```

- **L4503–4504** · `while` · 2 行 · 嵌套0 · 函数 `parse_nth_arg`

  ```c
   4503	        while (*q && hpe_is_space(*q))
   4504	            q++;
  ```

- **L4550–4558** · `while` · 9 行 · 嵌套0 · 函数 `find_matching_paren`

  ```c
   4550	    while (close < end && depth > 0) {
   4551	        if (*close == '(')
   4552	            depth++;
   4553	        else if (*close == ')')
   4554	            depth--;
   4555	        if (depth == 0)
   4556	            break;
   4557	        close++;
   4558	    }
  ```

- **L4581–4582** · `for` · 2 行 · 嵌套0 · 函数 `parse_sel_arg_list`

  ```c
   4581	        for (i = 0; i < tmp.selector_count; i++)
   4582	            (*arr)[i] = tmp.selectors[i];
  ```

- **L4819–4820** · `while` · 2 行 · 嵌套0 · 函数 `dissect_attr_expr`

  ```c
   4819	    while (*sp && *sp != ' ' && *sp != '=')
   4820	        *namep++ = *sp++;
  ```

- **L4822–4823** · `while` · 2 行 · 嵌套0 · 函数 `dissect_attr_expr`

  ```c
   4822	    while (*sp == ' ')
   4823	        sp++;
  ```

- **L4830–4831** · `while` · 2 行 · 嵌套0 · 函数 `dissect_attr_expr`

  ```c
   4830	        while (*sp == ' ')
   4831	            sp++;
  ```

- **L4837–4838** · `while` · 2 行 · 嵌套0 · 函数 `dissect_attr_expr`

  ```c
   4837	        while (*sp == ' ')
   4838	            sp++;
  ```

- **L4880–4881** · `for` · 2 行 · 嵌套0 · 函数 `compound_add_attr`

  ```c
   4880	    for (j = 0; aname[j]; j++)
   4881	        ((char *)aname)[j] = (char)hpe_ascii_lower((unsigned char)aname[j]);
  ```

- **L4911–4912** · `while` · 2 行 · 嵌套0 · 函数 `parse_attr_selector`

  ```c
   4911	    while (close < end && *close != ']')
   4912	        close++;
  ```

- **L4950–4951** · `for` · 2 行 · 嵌套0 · 函数 `parse_compound`

  ```c
   4950	        for (i = 0; ident[i]; i++)
   4951	            ident[i] = (char)hpe_ascii_lower((unsigned char)ident[i]);
  ```

- **L4955–4968** · `while` · 14 行 · 嵌套0 · 函数 `parse_compound`

  ```c
   4955	    while (p < end) {
   4956	        if (*p == '.' || *p == '#') {
   4957	            if (!parse_class_or_id(out, &p, end, ident, sizeof(ident)))
   4958	                return 0;
   4959	        } else if (*p == ':') {
   4960	            if (!parse_pseudo(out, &p, end, ident, sizeof(ident)))
   4961	                return 0;
   4962	        } else if (*p == '[') {
   4963	            if (!parse_attr_selector(out, &p, end))
   4964	                return 0;
   4965	        } else {
   4966	            break;
   4967	        }
   4968	    }
  ```

- **L4996–5000** · `while` · 5 行 · 嵌套0 · 函数 `compound_specificity`

  ```c
   4996	        while (bits) {
   4997	            if (bits & 1u)
   4998	                spec += 10;
   4999	            bits >>= 1;
   5000	        }
  ```

- **L5006–5011** · `for` · 6 行 · 嵌套0 · 函数 `compound_specificity`

  ```c
   5006	        for (i = 0; i < part->is_count; i++) {
   5007	            int best = 0;
   5008	            for (j = 0; j < part->is_list[i].count; j++)
   5009	                best = HPE_MAX(best, part->is_list[i].specificity);
   5010	            spec += best;
   5011	        }
  ```

- **L5008–5009** · `for` · 2 行 · 嵌套1 · 函数 `compound_specificity`

  ```c
   5008	            for (j = 0; j < part->is_list[i].count; j++)
   5009	                best = HPE_MAX(best, part->is_list[i].specificity);
  ```

- **L5012–5017** · `for` · 6 行 · 嵌套0 · 函数 `compound_specificity`

  ```c
   5012	        for (i = 0; i < part->not_count; i++) {
   5013	            int best = 0;
   5014	            for (j = 0; j < part->not_list[i].count; j++)
   5015	                best = HPE_MAX(best, part->not_list[i].specificity);
   5016	            spec += best;
   5017	        }
  ```

- **L5014–5015** · `for` · 2 行 · 嵌套1 · 函数 `compound_specificity`

  ```c
   5014	            for (j = 0; j < part->not_list[i].count; j++)
   5015	                best = HPE_MAX(best, part->not_list[i].specificity);
  ```

- **L5062–5063** · `for` · 2 行 · 嵌套0 · 函数 `selector_free`

  ```c
   5062	    for (i = 0; i < sel->count; i++)
   5063	        compound_free(&sel->parts[i]);
  ```

- **L5082–5083** · `for` · 2 行 · 嵌套0 · 函数 `rule_free`

  ```c
   5082	    for (i = 0; i < rule->selector_count; i++)
   5083	        selector_free(&rule->selectors[i]);
  ```

- **L5119–5120** · `while` · 2 行 · 嵌套0 · 函数 `read_combinator`

  ```c
   5119	    while (q < end && hpe_is_space(*q))
   5120	        q++;
  ```

- **L5145–5167** · `while` · 23 行 · 嵌套0 · 函数 `parse_one_selector`

  ```c
   5145	    while (q < part_end) {
   5146	        int comb = HPE_COMB_DESCENDANT;
   5147	        HpeCompound comp = {0};
   5148	
   5149	        while (q < part_end && hpe_is_space(*q))
   5150	            q++;
   5151	        if (!first) {
   5152	            /* leading whitespace was already skipped above, so any token that is
   5153	             * not an explicit combinator means the parts were space-separated:
   5154	             * descendant */
   5155	            comb = read_combinator(&q, part_end);
   5156	        }
   5157	        if (q >= part_end)
   5158	            break;
   5159	        if (!parse_compound(&q, part_end, &comp)) {
   5160	            compound_free(&comp);
   5161	            sel->count = -1;
   5162	            break;
   5163	        }
   5164	        comp.comb = first ? HPE_COMB_DESCENDANT : comb;
   5165	        selector_add_part(sel, &comp);
   5166	        first = 0;
   5167	    }
  ```

- **L5149–5150** · `while` · 2 行 · 嵌套1 · 函数 `parse_one_selector`

  ```c
   5149	        while (q < part_end && hpe_is_space(*q))
   5150	            q++;
  ```

- **L5187–5217** · `while` · 31 行 · 嵌套0 · 函数 `parse_selector_list` ⚠ 长体31行

  ```c
   5187	    while (p < end) {
   5188	        const char *part_start = p;
   5189	        const char *part_end = NULL;
   5190	        HpeSelector sel = {0};
   5191	        int depth = 0;
   5192	
   5193	        /* a comma only separates selectors at parenthesis depth 0, so the
   5194	         * argument lists of :not()/:is()/:where() stay intact */
   5195	        while (p < end) {
   5196	            if (*p == '(')
   5197	                depth++;
   5198	            else if (*p == ')')
   5199	                depth--;
   5200	            else if (*p == ',' && depth == 0)
   5201	                break;
   5202	            p++;
   5203	        }
   5204	        part_end = p;
   5205	        if (p < end)
   5206	            p++;
   5207	
   5208	        parse_one_selector(part_start, part_end, &sel);
   5209	        if (sel.count > 0) {
   5210	            rule->selectors = (HpeSelector *)hpe_grow(rule->selectors, &rule->selector_cap,
   5211	                                                      (size_t)rule->selector_count + 1,
   5212	                                                      sizeof(HpeSelector));
   5213	            rule->selectors[rule->selector_count++] = sel;
   5214	        } else {
   5215	            selector_free(&sel);
   5216	        }
   5217	    }
  ```

- **L5195–5203** · `while` · 9 行 · 嵌套1 · 函数 `parse_selector_list`

  ```c
   5195	        while (p < end) {
   5196	            if (*p == '(')
   5197	                depth++;
   5198	            else if (*p == ')')
   5199	                depth--;
   5200	            else if (*p == ',' && depth == 0)
   5201	                break;
   5202	            p++;
   5203	        }
  ```

- **L5239–5248** · `while` · 10 行 · 嵌套0 · 函数 `class_list_contains`

  ```c
   5239	    while (*p) {
   5240	        const char *start = NULL;
   5241	        while (*p && hpe_is_space(*p))
   5242	            p++;
   5243	        start = p;
   5244	        while (*p && !hpe_is_space(*p))
   5245	            p++;
   5246	        if ((size_t)(p - start) == n && !strncmp(start, name, n))
   5247	            return 1;
   5248	    }
  ```

- **L5241–5242** · `while` · 2 行 · 嵌套1 · 函数 `class_list_contains`

  ```c
   5241	        while (*p && hpe_is_space(*p))
   5242	            p++;
  ```

- **L5244–5245** · `while` · 2 行 · 嵌套1 · 函数 `class_list_contains`

  ```c
   5244	        while (*p && !hpe_is_space(*p))
   5245	            p++;
  ```

- **L5271–5280** · `while` · 10 行 · 嵌套0 · 函数 `attr_word_contains`

  ```c
   5271	    while (*p) {
   5272	        const char *start = NULL;
   5273	        while (*p && hpe_is_space(*p))
   5274	            p++;
   5275	        start = p;
   5276	        while (*p && !hpe_is_space(*p))
   5277	            p++;
   5278	        if ((size_t)(p - start) == vlen && !strncmp(start, val, vlen))
   5279	            return 1;
   5280	    }
  ```

- **L5273–5274** · `while` · 2 行 · 嵌套1 · 函数 `attr_word_contains`

  ```c
   5273	        while (*p && hpe_is_space(*p))
   5274	            p++;
  ```

- **L5276–5277** · `while` · 2 行 · 嵌套1 · 函数 `attr_word_contains`

  ```c
   5276	        while (*p && !hpe_is_space(*p))
   5277	            p++;
  ```

- **L5379–5384** · `for` · 6 行 · 嵌套0 · 函数 `elem_index_of`

  ```c
   5379	    for (p = node->parent->first_child; p; p = p->next_sibling) {
   5380	        if (p == node)
   5381	            break;
   5382	        if (p->type == HPE_NODE_ELEMENT && (!of_type || (p->tag && node->tag && !strcmp(p->tag, node->tag))))
   5383	            idx++;
   5384	    }
  ```

- **L5385–5388** · `for` · 4 行 · 嵌套0 · 函数 `elem_index_of`

  ```c
   5385	    for (p = node->next_sibling; p; p = p->next_sibling) {
   5386	        if (p->type == HPE_NODE_ELEMENT && (!of_type || (p->tag && node->tag && !strcmp(p->tag, node->tag))))
   5387	            n++;
   5388	    }
  ```

- **L5409–5420** · `for` · 12 行 · 嵌套0 · 函数 `element_is_empty`

  ```c
   5409	    for (p = node->first_child; p; p = p->next_sibling) {
   5410	        if (p->type == HPE_NODE_ELEMENT)
   5411	            return 0;
   5412	        if (p->type == HPE_NODE_TEXT && p->text && p->text[0]) {
   5413	            const char *s = p->text;
   5414	            while (*s) {
   5415	                if (!hpe_is_space(*s))
   5416	                    return 0;
   5417	                s++;
   5418	            }
   5419	        }
   5420	    }
  ```

- **L5414–5418** · `while` · 5 行 · 嵌套1 · 函数 `element_is_empty`

  ```c
   5414	            while (*s) {
   5415	                if (!hpe_is_space(*s))
   5416	                    return 0;
   5417	                s++;
   5418	            }
  ```

- **L5555–5558** · `for` · 4 行 · 嵌套0 · 函数 `compound_ident_matches`

  ```c
   5555	        for (i = 0; i < c->class_count; i++) {
   5556	            if (!class_list_contains(cls, c->classes[i]))
   5557	                return 0;
   5558	        }
  ```

- **L5560–5564** · `for` · 5 行 · 嵌套0 · 函数 `compound_ident_matches`

  ```c
   5560	    for (i = 0; i < c->attr_count; i++) {
   5561	        const HpeAttrSel *as = &c->attrs[i];
   5562	        if (!attr_op_matches(as, hpe_dom_attr(node, as->name)))
   5563	            return 0;
   5564	    }
  ```

- **L5581–5587** · `for` · 7 行 · 嵌套0 · 函数 `compound_logical_matches`

  ```c
   5581	    for (i = 0; i < c->not_count; i++) {
   5582	        int j = 0;
   5583	        for (j = 0; j < c->not_list[i].count; j++) {
   5584	            if (selector_matches(&c->not_list[i], node))
   5585	                return 0; /* :not(...) — any hit fails */
   5586	        }
   5587	    }
  ```

- **L5583–5586** · `for` · 4 行 · 嵌套1 · 函数 `compound_logical_matches`

  ```c
   5583	        for (j = 0; j < c->not_list[i].count; j++) {
   5584	            if (selector_matches(&c->not_list[i], node))
   5585	                return 0; /* :not(...) — any hit fails */
   5586	        }
  ```

- **L5590–5594** · `for` · 5 行 · 嵌套0 · 函数 `compound_logical_matches`

  ```c
   5590	        for (i = 0; i < c->is_count && !any; i++) {
   5591	            int j = 0;
   5592	            for (j = 0; j < c->is_list[i].count && !any; j++)
   5593	                any = selector_matches(&c->is_list[i], node);
   5594	        }
  ```

- **L5592–5593** · `for` · 2 行 · 嵌套1 · 函数 `compound_logical_matches`

  ```c
   5592	            for (j = 0; j < c->is_list[i].count && !any; j++)
   5593	                any = selector_matches(&c->is_list[i], node);
  ```

- **L5655–5656** · `for` · 2 行 · 嵌套0 · 函数 `hpe_css_selector_matches`

  ```c
   5655	    for (i = 0; i < rule.selector_count && !hit; i++)
   5656	        hit = selector_matches(&rule.selectors[i], node);
  ```

- **L5685–5716** · `while` · 32 行 · 嵌套0 · 函数 `selector_matches` ⚠ 长体32行

  ```c
   5685	    while (part >= 0) {
   5686	        const HpeCompound *c = &sel->parts[part];
   5687	        if (c->comb == HPE_COMB_CHILD) {
   5688	            cur = cur->parent;
   5689	            if (!cur || !compound_matches(c, cur))
   5690	                return 0;
   5691	        } else if (c->comb == HPE_COMB_ADJ_SIBLING) {
   5692	            cur = hpe_dom_prev_sibling(cur);
   5693	            if (!cur || !compound_matches(c, cur))
   5694	                return 0;
   5695	        } else if (c->comb == HPE_COMB_GEN_SIBLING) {
   5696	            const HpeDomNode *s = hpe_dom_prev_sibling(cur);
   5697	            int ok = 0;
   5698	            while (s) {
   5699	                if (compound_matches(c, s)) {
   5700	                    ok = 1;
   5701	                    break;
   5702	                }
   5703	                s = hpe_dom_prev_sibling(s);
   5704	            }
   5705	            if (!ok)
   5706	                return 0;
   5707	            cur = s;
   5708	        } else { /* descendant */
   5709	            cur = cur->parent;
   5710	            while (cur && !compound_matches(c, cur))
   5711	                cur = cur->parent;
   5712	            if (!cur)
   5713	                return 0;
   5714	        }
   5715	        part--;
   5716	    }
  ```

- **L5698–5704** · `while` · 7 行 · 嵌套1 · 函数 `selector_matches`

  ```c
   5698	            while (s) {
   5699	                if (compound_matches(c, s)) {
   5700	                    ok = 1;
   5701	                    break;
   5702	                }
   5703	                s = hpe_dom_prev_sibling(s);
   5704	            }
  ```

- **L5710–5711** · `while` · 2 行 · 嵌套1 · 函数 `selector_matches`

  ```c
   5710	            while (cur && !compound_matches(c, cur))
   5711	                cur = cur->parent;
  ```

- **L5774–5775** · `while` · 2 行 · 嵌套0 · 函数 `media_feature_value`

  ```c
   5774	    while (end && hpe_is_space(*end))
   5775	        end++;
  ```

- **L5778–5779** · `while` · 2 行 · 嵌套0 · 函数 `media_feature_value`

  ```c
   5778	    while (end && hpe_is_space(*end))
   5779	        end++;
  ```

- **L5867–5868** · `while` · 2 行 · 嵌套0 · 函数 `media_parse_type`

  ```c
   5867	    while (*sp && !hpe_is_space(*sp))
   5868	        sp++;
  ```

- **L5898–5913** · `while` · 16 行 · 嵌套0 · 函数 `media_parse_alt_body`

  ```c
   5898	    while (*q) {
   5899	        if (*q == '(') {
   5900	            media_parse_condition(&q, alt);
   5901	        } else {
   5902	            media_parse_type(&q, alt);
   5903	        }
   5904	        while (*q && hpe_is_space(*q))
   5905	            q++;
   5906	        if (hpe_starts_with_i(q, "and")) {
   5907	            q = hpe_trim(q + 3);
   5908	        } else if (*q == '(') {
   5909	            continue;
   5910	        } else {
   5911	            break;
   5912	        }
   5913	    }
  ```

- **L5904–5905** · `while` · 2 行 · 嵌套1 · 函数 `media_parse_alt_body`

  ```c
   5904	        while (*q && hpe_is_space(*q))
   5905	            q++;
  ```

- **L5938–5957** · `while` · 20 行 · 嵌套0 · 函数 `parse_media_query`

  ```c
   5938	    while (p < end) {
   5939	        const char *seg_end = p;
   5940	        char *buf = NULL;
   5941	        char *q = NULL;
   5942	
   5943	        if (ai >= HPE_MEDIA_MAX_ALT)
   5944	            break;
   5945	        while (seg_end < end && *seg_end != ',')
   5946	            seg_end++;
   5947	
   5948	        mq->alts[ai].type = HPE_MTYPE_UNSET;
   5949	        /* operate on a NUL-terminated copy so the tokeniser can be reused */
   5950	        buf = hpe_strndup(p, (size_t)(seg_end - p));
   5951	        q = hpe_trim(buf);
   5952	        mq->alts[ai].negate = media_consume_qualifier(&q);
   5953	        media_parse_alt_body(q, &mq->alts[ai]);
   5954	        hpe_free(buf);
   5955	        ai++;
   5956	        p = (seg_end < end) ? seg_end + 1 : seg_end;
   5957	    }
  ```

- **L5945–5946** · `while` · 2 行 · 嵌套1 · 函数 `parse_media_query`

  ```c
   5945	        while (seg_end < end && *seg_end != ',')
   5946	            seg_end++;
  ```

- **L5978–6003** · `for` · 26 行 · 嵌套0 · 函数 `media_alt_matches`

  ```c
   5978	    for (alt = 0; alt < mq->alt_count; alt++) {
   5979	        int match = 1;
   5980	        int i = 0;
   5981	        if (mq->alts[alt].unknown)
   5982	            match = 0;
   5983	        if (mq->alts[alt].type == HPE_MTYPE_PRINT)
   5984	            match = 0; /* the engine is a screen medium */
   5985	        /* an unset type is `all` */
   5986	        for (i = 0; i < mq->alts[alt].cond_count; i++) {
   5987	            int f = mq->alts[alt].conds[i].feature;
   5988	            float v = mq->alts[alt].conds[i].value;
   5989	            switch (f) {
   5990	            case HPE_MF_MIN_WIDTH: match = match && (vw >= v); break;
   5991	            case HPE_MF_MAX_WIDTH: match = match && (vw <= v); break;
   5992	            case HPE_MF_MIN_HEIGHT: match = match && (vh >= v); break;
   5993	            case HPE_MF_MAX_HEIGHT: match = match && (vh <= v); break;
   5994	            case HPE_MF_WIDTH: match = match && ((int)vw == (int)v); break;
   5995	            case HPE_MF_HEIGHT: match = match && ((int)vh == (int)v); break;
   5996	            default: match = 0; break;
   5997	            }
   5998	        }
   5999	        if (mq->alts[alt].negate)
   6000	            match = !match;
   6001	        if (match)
   6002	            return 1;
   6003	    }
  ```

- **L5986–5998** · `for` · 13 行 · 嵌套1 · 函数 `media_alt_matches`

  ```c
   5986	        for (i = 0; i < mq->alts[alt].cond_count; i++) {
   5987	            int f = mq->alts[alt].conds[i].feature;
   5988	            float v = mq->alts[alt].conds[i].value;
   5989	            switch (f) {
   5990	            case HPE_MF_MIN_WIDTH: match = match && (vw >= v); break;
   5991	            case HPE_MF_MAX_WIDTH: match = match && (vw <= v); break;
   5992	            case HPE_MF_MIN_HEIGHT: match = match && (vh >= v); break;
   5993	            case HPE_MF_MAX_HEIGHT: match = match && (vh <= v); break;
   5994	            case HPE_MF_WIDTH: match = match && ((int)vw == (int)v); break;
   5995	            case HPE_MF_HEIGHT: match = match && ((int)vh == (int)v); break;
   5996	            default: match = 0; break;
   5997	            }
   5998	        }
  ```

- **L6044–6055** · `for` · 12 行 · 嵌套0 · 函数 `skip_ws_comments` ⚠ 无界循环

  ```c
   6044	    for (;;) {
   6045	        while (p < end && hpe_is_space(*p))
   6046	            p++;
   6047	        if (p + 1 < end && p[0] == '/' && p[1] == '*') {
   6048	            const char *q = p + 2;
   6049	            while (q + 1 < end && !(q[0] == '*' && q[1] == '/'))
   6050	                q++;
   6051	            p = (q + 1 < end) ? q + 2 : end;
   6052	            continue;
   6053	        }
   6054	        break;
   6055	    }
  ```

- **L6045–6046** · `while` · 2 行 · 嵌套1 · 函数 `skip_ws_comments`

  ```c
   6045	        while (p < end && hpe_is_space(*p))
   6046	            p++;
  ```

- **L6049–6050** · `while` · 2 行 · 嵌套1 · 函数 `skip_ws_comments`

  ```c
   6049	            while (q + 1 < end && !(q[0] == '*' && q[1] == '/'))
   6050	                q++;
  ```

- **L6077–6084** · `while` · 8 行 · 嵌套0 · 函数 `find_block_end`

  ```c
   6077	    while (scan < end && depth > 0) {
   6078	        if (*scan == '{')
   6079	            depth++;
   6080	        else if (*scan == '}')
   6081	            depth--;
   6082	        if (depth > 0)
   6083	            scan++;
   6084	    }
  ```

- **L6107–6108** · `for` · 2 行 · 嵌套0 · 函数 `sheet_add_rule`

  ```c
   6107	        for (k = 0; k < mq_depth; k++)
   6108	            rule->mq[k] = mq_stack[k];
  ```

- **L6203–6206** · `for` · 4 行 · 嵌套0 · 函数 `supports_value_ok`

  ```c
   6203	    for (i = 0; tbl[i]; i++) {
   6204	        if (!strcmp(tbl[i], value))
   6205	            return 1;
   6206	    }
  ```

- **L6240–6241** · `while` · 2 行 · 嵌套0 · 函数 `supports_condition_ok`

  ```c
   6240	    while (len > 0 && (*text == ' ' || *text == '\t' || *text == '\n'))
   6241	        text++, len--;
  ```

- **L6242–6243** · `while` · 2 行 · 嵌套0 · 函数 `supports_condition_ok`

  ```c
   6242	    while (len > 0 && (text[len - 1] == ' ' || text[len - 1] == '\t' || text[len - 1] == '\n'))
   6243	        len--;
  ```

- **L6254–6259** · `for` · 6 行 · 嵌套0 · 函数 `supports_condition_ok`

  ```c
   6254	    for (i = 0; i < prop_count; i++) {
   6255	        if (!strcmp(k_prop_table[i].name, buf)) {
   6256	            known = 1;
   6257	            break;
   6258	        }
   6259	    }
  ```

- **L6269–6270** · `while` · 2 行 · 嵌套0 · 函数 `supports_condition_ok`

  ```c
   6269	        while (vlen > 0 && (val[0] == ' ' || val[0] == '\t'))
   6270	            val++, vlen--;
  ```

- **L6271–6272** · `while` · 2 行 · 嵌套0 · 函数 `supports_condition_ok`

  ```c
   6271	        while (vlen > 0 && (val[vlen - 1] == ' ' || val[vlen - 1] == '\t'))
   6272	            val[--vlen] = '\0';
  ```

- **L6311–6325** · `for` · 15 行 · 嵌套0 · 函数 `supports_unwrap_parens`

  ```c
   6311	    for (i = 0; i < len; i++) {
   6312	        if (buf[i] == '(')
   6313	            depth++;
   6314	        else if (buf[i] == ')') {
   6315	            depth--;
   6316	            if (depth == 0) {
   6317	                if (i == len - 1) {
   6318	                    if (strchr(buf + 1, ':') && !strchr(buf + 1, '('))
   6319	                        return 2; /* a bare (prop: value) group */
   6320	                    return 1;
   6321	                }
   6322	                break; /* the leading group is only part of the condition */
   6323	            }
   6324	        }
   6325	    }
  ```

- **L6349–6366** · `for` · 18 行 · 嵌套0 · 函数 `supports_eval_split`

  ```c
   6349	    for (i = 0; i + 5 <= len; i++) {
   6350	        if (buf[i] == '(')
   6351	            depth++;
   6352	        else if (buf[i] == ')')
   6353	            depth--;
   6354	        else if (depth == 0) {
   6355	            if (!strncmp(buf + i, " and ", 5)) {
   6356	                op = buf + i;
   6357	                leave = 5;
   6358	            } else if (!strncmp(buf + i, " or ", 4)) {
   6359	                op = buf + i;
   6360	                leave = 4;
   6361	            } else {
   6362	                continue;
   6363	            }
   6364	            break;
   6365	        }
   6366	    }
  ```

- **L6396–6397** · `while` · 2 行 · 嵌套0 · 函数 `eval_supports`

  ```c
   6396	    while (len > 0 && (*text == ' ' || *text == '\t' || *text == '\n'))
   6397	        text++, len--;
  ```

- **L6398–6399** · `while` · 2 行 · 嵌套0 · 函数 `eval_supports`

  ```c
   6398	    while (len > 0 && (text[len - 1] == ' ' || text[len - 1] == '\t' || text[len - 1] == '\n'))
   6399	        len--;
  ```

- **L6437–6438** · `while` · 2 行 · 嵌套0 · 函数 `kf_pct_from_selector`

  ```c
   6437	    while (len > 0 && (*p == ' ' || *p == '\t' || *p == '\n'))
   6438	        p++, len--;
  ```

- **L6439–6440** · `while` · 2 行 · 嵌套0 · 函数 `kf_pct_from_selector`

  ```c
   6439	    while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == '\t' || p[len - 1] == '\n'))
   6440	        len--;
  ```

- **L6461–6465** · `for` · 5 行 · 嵌套0 · 函数 `kf_stops_clear`

  ```c
   6461	    for (i = 0; i < kf->stop_count; i++) {
   6462	        if (kf->stops[i].decl)
   6463	            hpe_free(kf->stops[i].decl);
   6464	        kf->stops[i].decl = NULL;
   6465	    }
  ```

- **L6503–6513** · `while` · 11 行 · 嵌套0 · 函数 `kf_parse_stop`

  ```c
   6503	    while (p < end && *p != '{') {
   6504	        const char *q = p;
   6505	        while (q < end && *q != '{' && *q != ',')
   6506	            q++;
   6507	        if (pct_count < (int)(sizeof(pcts) / sizeof(pcts[0]))) {
   6508	            int pct = kf_pct_from_selector(p, (int)(q - p));
   6509	            if (pct >= 0)
   6510	                pcts[pct_count++] = pct;
   6511	        }
   6512	        p = (*q == ',') ? q + 1 : q;
   6513	    }
  ```

- **L6505–6506** · `while` · 2 行 · 嵌套1 · 函数 `kf_parse_stop`

  ```c
   6505	        while (q < end && *q != '{' && *q != ',')
   6506	            q++;
  ```

- **L6521–6522** · `for` · 2 行 · 嵌套0 · 函数 `kf_parse_stop`

  ```c
   6521	    for (i = 0; i < pct_count; i++)
   6522	        kf_fill_stop(kf, pcts[i], decl_start, (size_t)(scan - decl_start));
  ```

- **L6544–6545** · `while` · 2 行 · 嵌套0 · 函数 `parse_keyframes`

  ```c
   6544	    while (n > 0 && (*prelude == ' ' || *prelude == '\t' || *prelude == '\n'))
   6545	        prelude++, n--;
  ```

- **L6546–6547** · `while` · 2 行 · 嵌套0 · 函数 `parse_keyframes`

  ```c
   6546	    while (n > 0 && (prelude[n - 1] == ' ' || prelude[n - 1] == '\t' || prelude[n - 1] == '\n'))
   6547	        n--;
  ```

- **L6555–6561** · `while` · 7 行 · 嵌套0 · 函数 `parse_keyframes`

  ```c
   6555	    while (p < block_end) {
   6556	        while (p < block_end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
   6557	            p++;
   6558	        if (p >= block_end)
   6559	            break;
   6560	        kf_parse_stop(kf, &p, block_end);
   6561	    }
  ```

- **L6556–6557** · `while` · 2 行 · 嵌套1 · 函数 `parse_keyframes`

  ```c
   6556	        while (p < block_end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
   6557	            p++;
  ```

- **L6577–6578** · `for` · 2 行 · 嵌套0 · 函数 `property_parse_desc`

  ```c
   6577	    for (i = 0; p + i < semi; i++)
   6578	        if (p[i] == ':') { colon = p + i; break; }
  ```

- **L6622–6628** · `while` · 7 行 · 嵌套0 · 函数 `parse_property_rule`

  ```c
   6622	    while (p < end) {
   6623	        const char *semi = p;
   6624	        while (semi < end && *semi != ';')
   6625	            semi++;
   6626	        property_parse_desc(&reg, p, semi);
   6627	        p = semi < end ? semi + 1 : end;
   6628	    }
  ```

- **L6624–6625** · `while` · 2 行 · 嵌套1 · 函数 `parse_property_rule`

  ```c
   6624	        while (semi < end && *semi != ';')
   6625	            semi++;
  ```

- **L6629–6631** · `for` · 3 行 · 嵌套0 · 函数 `parse_property_rule`

  ```c
   6629	    for (i = 0; i < sheet->prop_count; i++)
   6630	        if (!strcmp(sheet->props[i].name, reg.name))
   6631	            break;
  ```

- **L6722–6733** · `while` · 12 行 · 嵌套0 · 函数 `find_decl_block_end`

  ```c
   6722	    while (scan < end && *scan != '}') {
   6723	        if (*scan == '"' || *scan == '\'') {
   6724	            char quote = *scan++;
   6725	
   6726	            while (scan < end && *scan != quote)
   6727	                scan++;
   6728	            if (scan < end)
   6729	                scan++;
   6730	            continue;
   6731	        }
   6732	        scan++;
   6733	    }
  ```

- **L6726–6727** · `while` · 2 行 · 嵌套1 · 函数 `find_decl_block_end`

  ```c
   6726	            while (scan < end && *scan != quote)
   6727	                scan++;
  ```

- **L6763–6764** · `while` · 2 行 · 嵌套0 · 函数 `parse_style_rule`

  ```c
   6763	    while (p < end && *p != '{')
   6764	        p++;
  ```

- **L6820–6835** · `while` · 16 行 · 嵌套0 · 函数 `css_parse_into`

  ```c
   6820	    while (p < end) {
   6821	        skip_ws_comments(&p, end);
   6822	        if (p >= end)
   6823	            break;
   6824	        if (*p == '@') {
   6825	            const char *q = p;
   6826	
   6827	            while (q < end && *q != '{' && *q != ';')
   6828	                q++;
   6829	            if (q >= end)
   6830	                break;
   6831	            parse_at_rule(sheet, &p, q, end, mq_stack, mq_depth);
   6832	        } else {
   6833	            parse_style_rule(sheet, &p, end, mq_stack, mq_depth);
   6834	        }
   6835	    }
  ```

- **L6827–6828** · `while` · 2 行 · 嵌套1 · 函数 `css_parse_into`

  ```c
   6827	            while (q < end && *q != '{' && *q != ';')
   6828	                q++;
  ```

- **L6895–6896** · `for` · 2 行 · 嵌套0 · 函数 `hpe_css_free`

  ```c
   6895	    for (i = 0; i < sheet->rule_count; i++)
   6896	        rule_free(&sheet->rules[i]);
  ```

- **L6899–6900** · `for` · 2 行 · 嵌套0 · 函数 `hpe_css_free`

  ```c
   6899	    for (i = 0; i < sheet->kf_count; i++)
   6900	        kf_stops_clear(&sheet->kf[i]);
  ```

- **L6927–6936** · `for` · 10 行 · 嵌套0 · 函数 `apply_box_edges`

  ```c
   6927	    for (i = 0; i < 4; i++) {
   6928	        if (s & (HPE_PROP_MARGIN_TOP << i))
   6929	            dst->margin[i] = src->margin[i];
   6930	        if (s & (HPE_PROP_PADDING_TOP << i))
   6931	            dst->padding[i] = src->padding[i];
   6932	        if (s & (HPE_PROP_BORDER_TOP << i))
   6933	            dst->border_w[i] = src->border_w[i];
   6934	        if (s & (HPE_PROP_INSET_TOP << i))
   6935	            dst->inset[i] = src->inset[i];
   6936	    }
  ```

- **L6938–6939** · `for` · 2 行 · 嵌套0 · 函数 `apply_box_edges`

  ```c
   6938	        for (i = 0; i < 4; i++)
   6939	            dst->border_w[i] = src->border_w[i];
  ```

- **L7087–7091** · `for` · 5 行 · 嵌套0 · 函数 `apply_scalar_table`

  ```c
   7087	    for (i = 0; i < count; i++) {
   7088	        if (mask & tbl[i].bit)
   7089	            memcpy((char *)dst + tbl[i].offset, (const char *)src + tbl[i].offset,
   7090	                   tbl[i].size);
   7091	    }
  ```

- **L7148–7154** · `for` · 7 行 · 嵌套0 · 函数 `apply_border_color_resolved`

  ```c
   7148	    for (i = 0; i < 4; i++) {
   7149	        uint64_t bit = HPE_PROP2_BORDER_TOP_COLOR << i;
   7150	        if (s2 & bit)
   7151	            dst->border_colors[i] = src->border_colors[i];
   7152	        else if (s & HPE_PROP_BORDER_COLOR)
   7153	            dst->border_colors[i] = src->border_color;
   7154	    }
  ```

- **L7191–7192** · `for` · 2 行 · 嵌套0 · 函数 `apply_decl_masked`

  ```c
   7191	        for (i = 0; i < 4; i++)
   7192	            dst->border_colors[i] = src->border_color;
  ```

- **L7238–7239** · `for` · 2 行 · 嵌套0 · 函数 `var_append`

  ```c
   7238	    for (i = 0; i < n && *len + 1 < cap; i++)
   7239	        out[(*len)++] = s[i];
  ```

- **L7250–7264** · `for` · 15 行 · 嵌套0 · 函数 `var_close`

  ```c
   7250	    for (; p < end; p++) {
   7251	        if (quote) {
   7252	            if (*p == quote)
   7253	                quote = 0;
   7254	            continue;
   7255	        }
   7256	        if (*p == '"' || *p == '\'') {
   7257	            quote = *p;
   7258	            continue;
   7259	        }
   7260	        if (*p == '(')
   7261	            depth++;
   7262	        else if (*p == ')' && depth-- == 0)
   7263	            return p;
   7264	    }
  ```

- **L7285–7326** · `while` · 42 行 · 嵌套0 · 函数 `var_resolve` ⚠ 长体42行

  ```c
   7285	    while (p < end) {
   7286	        const char *at = strstr(p, "var(");
   7287	        const char *arg = NULL, *close = NULL, *stop = NULL, *comma = NULL, *q = NULL;
   7288	        char *name = NULL, *nmp = NULL;
   7289	        char part[HPE_CUSTOM_VALUE_MAX * 2] = {0};
   7290	        int idx = 0, d = 0;
   7291	
   7292	        if (!at || at >= end) {
   7293	            var_append(out, cap, &olen, p, (size_t)(end - p));
   7294	            break;
   7295	        }
   7296	        var_append(out, cap, &olen, p, (size_t)(at - p));
   7297	        arg = at + 4;
   7298	        close = var_close(arg, end);
   7299	        if (!close) {
   7300	            var_append(out, cap, &olen, "var(", 4);
   7301	            p = arg;
   7302	            continue;
   7303	        }
   7304	        for (q = arg; q < close; q++) {
   7305	            if (*q == '(') d++;
   7306	            else if (*q == ')') d--;
   7307	            else if (*q == ',' && d == 0) { comma = q; break; }
   7308	        }
   7309	        stop = comma ? comma : close;
   7310	        name = hpe_strndup(arg, (size_t)(stop - arg));
   7311	        nmp = hpe_trim(name);
   7312	        if (nmp[0] == '-' && nmp[1] == '-')
   7313	            nmp += 2;
   7314	        idx = custom_find(style, nmp);
   7315	        if (idx >= 0)
   7316	            var_resolve(style, style->custom[idx].value, part, sizeof(part), depth + 1);
   7317	        else if (comma) {
   7318	            char *fb = hpe_strndup(comma + 1, (size_t)(close - comma - 1));
   7319	            var_resolve(style, hpe_trim(fb), part, sizeof(part), depth + 1);
   7320	            hpe_free(fb);
   7321	        } else
   7322	            part[0] = '\0';
   7323	        hpe_free(name);
   7324	        var_append(out, cap, &olen, part, strlen(part));
   7325	        p = close + 1;
   7326	    }
  ```

- **L7304–7308** · `for` · 5 行 · 嵌套1 · 函数 `var_resolve`

  ```c
   7304	        for (q = arg; q < close; q++) {
   7305	            if (*q == '(') d++;
   7306	            else if (*q == ')') d--;
   7307	            else if (*q == ',' && d == 0) { comma = q; break; }
   7308	        }
  ```

- **L7344–7350** · `for` · 7 行 · 嵌套0 · 函数 `resolve_var_decls`

  ```c
   7344	    for (i = 0; i < n; i++) {
   7345	        var_resolve(style, queued[i].value, resolved, sizeof(resolved), 0);
   7346	        snprintf(decltext, sizeof(decltext), "%s: %s", queued[i].prop, resolved);
   7347	        hpe_css_parse_declarations(decltext, strlen(decltext), &tmp);
   7348	        if (tmp.set || tmp.set2)
   7349	            apply_decl(style, &tmp);
   7350	    }
  ```

- **L7361–7366** · `for` · 6 行 · 嵌套0 · 函数 `apply_property_registry`

  ```c
   7361	    for (i = 0; i < sheet->prop_count; i++) {
   7362	        const HpePropertyReg *r = &sheet->props[i];
   7363	        int idx = custom_find(style, r->name);
   7364	        if (idx < 0 || (!r->inherits && !style->custom[idx].declared))
   7365	            custom_set(style, r->name, r->initial, 0, 0);
   7366	    }
  ```

- **L7419–7422** · `for` · 4 行 · 嵌套0 · 函数 `inherit_parent_style`

  ```c
   7419	    for (i = 0; i < style->custom_count; i++) {
   7420	        style->custom[i] = parent->custom[i];
   7421	        style->custom[i].declared = 0;
   7422	    }
  ```

- **L7441–7444** · `for` · 4 行 · 嵌套0 · 函数 `rule_media_ok`

  ```c
   7441	    for (k = 0; k < rule->mq_depth; k++) {
   7442	        if (!media_alt_matches(&rule->mq[k], sheet->vw, sheet->vh))
   7443	            return 0;
   7444	    }
  ```

- **L7465–7469** · `for` · 5 行 · 嵌套0 · 函数 `rule_best_specificity`

  ```c
   7465	    for (j = 0; j < rule->selector_count; j++) {
   7466	        if (selector_matches(&rule->selectors[j], node) &&
   7467	            rule->selectors[j].specificity > best)
   7468	            best = rule->selectors[j].specificity;
   7469	    }
  ```

- **L7492–7506** · `for` · 15 行 · 嵌套0 · 函数 `collect_matches`

  ```c
   7492	    for (i = 0; i < sheet->rule_count; i++) {
   7493	        const HpeRule *rule = &sheet->rules[i];
   7494	        int best = 0;
   7495	
   7496	        if (!rule_media_ok(rule, sheet))
   7497	            continue;
   7498	        best = rule_best_specificity(rule, node);
   7499	        if (best < 0)
   7500	            continue;
   7501	        *matches = (HpeMatch *)hpe_grow(*matches, cap, *count + 1, sizeof(HpeMatch));
   7502	        (*matches)[*count].specificity = best;
   7503	        (*matches)[*count].order = rule->order;
   7504	        (*matches)[*count].decl = rule->decls;
   7505	        (*count)++;
   7506	    }
  ```

- **L7523–7532** · `for` · 10 行 · 嵌套0 · 函数 `sort_matches`

  ```c
   7523	    for (i = 1; i < n; i++) {
   7524	        HpeMatch key = m[i];
   7525	        j = i - 1;
   7526	        while (j >= 0 && (m[j].specificity > key.specificity ||
   7527	                          (m[j].specificity == key.specificity && m[j].order > key.order))) {
   7528	            m[j + 1] = m[j];
   7529	            j--;
   7530	        }
   7531	        m[j + 1] = key;
   7532	    }
  ```

- **L7526–7530** · `while` · 5 行 · 嵌套1 · 函数 `sort_matches`

  ```c
   7526	        while (j >= 0 && (m[j].specificity > key.specificity ||
   7527	                          (m[j].specificity == key.specificity && m[j].order > key.order))) {
   7528	            m[j + 1] = m[j];
   7529	            j--;
   7530	        }
  ```

- **L7549–7558** · `for` · 10 行 · 嵌套0 · 函数 `sort_imps`

  ```c
   7549	    for (i = 1; i < n; i++) {
   7550	        HpeImpMatch key = m[i];
   7551	        j = i - 1;
   7552	        while (j >= 0 && (m[j].specificity > key.specificity ||
   7553	                          (m[j].specificity == key.specificity && m[j].order > key.order))) {
   7554	            m[j + 1] = m[j];
   7555	            j--;
   7556	        }
   7557	        m[j + 1] = key;
   7558	    }
  ```

- **L7552–7556** · `while` · 5 行 · 嵌套1 · 函数 `sort_imps`

  ```c
   7552	        while (j >= 0 && (m[j].specificity > key.specificity ||
   7553	                          (m[j].specificity == key.specificity && m[j].order > key.order))) {
   7554	            m[j + 1] = m[j];
   7555	            j--;
   7556	        }
  ```

- **L7606–7607** · `for` · 2 行 · 嵌套0 · 函数 `apply_normal_declarations`

  ```c
   7606	    for (i = 0; i < n; i++)
   7607	        apply_decl(style, matches[i].decl);
  ```

- **L7632–7646** · `for` · 15 行 · 嵌套0 · 函数 `collect_imps`

  ```c
   7632	    for (i = 0; i < n; i++) {
   7633	        const HpeStyle *d = matches[i].decl;
   7634	        int has_imp = (d->imp || d->imp2) != 0;
   7635	
   7636	        for (j = 0; !has_imp && j < d->custom_count; j++)
   7637	            has_imp = d->custom[j].important;
   7638	        if (!has_imp)
   7639	            continue;
   7640	        *imps = (HpeImpMatch *)hpe_grow(*imps, cap, *count + 1, sizeof(HpeImpMatch));
   7641	        (*imps)[*count].decl = d;
   7642	        (*imps)[*count].specificity = matches[i].specificity;
   7643	        (*imps)[*count].order = matches[i].order;
   7644	        (*imps)[*count].inline_style = 0;
   7645	        (*count)++;
   7646	    }
  ```

- **L7636–7637** · `for` · 2 行 · 嵌套1 · 函数 `collect_imps`

  ```c
   7636	        for (j = 0; !has_imp && j < d->custom_count; j++)
   7637	            has_imp = d->custom[j].important;
  ```

- **L7652–7653** · `for` · 2 行 · 嵌套0 · 函数 `collect_imps`

  ```c
   7652	            for (i = 0; !has_imp && i < decl.custom_count; i++)
   7653	                has_imp = decl.custom[i].important;
  ```

- **L7683–7691** · `for` · 9 行 · 嵌套0 · 函数 `apply_important_pass`

  ```c
   7683	    for (i = 0; i < n; i++) {
   7684	        if (imps[i].inline_style) {
   7685	            HpeStyle decl = {0};
   7686	            parse_inline_style(node, &decl);
   7687	            apply_decl_important(style, &decl);
   7688	        } else {
   7689	            apply_decl_important(style, imps[i].decl);
   7690	        }
   7691	    }
  ```

- **L7747–7768** · `for` · 22 行 · 嵌套0 · 函数 `collect_pseudo_matches`

  ```c
   7747	    for (i = 0; i < sheet->rule_count; i++) {
   7748	        const HpeRule *rule = &sheet->rules[i];
   7749	        int best = -1;
   7750	        if (!rule_media_ok(rule, sheet))
   7751	            continue;
   7752	        for (j = 0; j < rule->selector_count; j++) {
   7753	            const HpeSelector *sel = &rule->selectors[j];
   7754	            if (!selector_has_pseudo_element(sel, which))
   7755	                continue;
   7756	            if (!selector_matches(sel, node))
   7757	                continue;
   7758	            if (sel->specificity > best)
   7759	                best = sel->specificity;
   7760	        }
   7761	        if (best < 0)
   7762	            continue;
   7763	        *matches = (HpeMatch *)hpe_grow(*matches, cap, *count + 1, sizeof(HpeMatch));
   7764	        (*matches)[*count].specificity = best;
   7765	        (*matches)[*count].order = rule->order;
   7766	        (*matches)[*count].decl = rule->decls;
   7767	        (*count)++;
   7768	    }
  ```

- **L7752–7760** · `for` · 9 行 · 嵌套1 · 函数 `collect_pseudo_matches`

  ```c
   7752	        for (j = 0; j < rule->selector_count; j++) {
   7753	            const HpeSelector *sel = &rule->selectors[j];
   7754	            if (!selector_has_pseudo_element(sel, which))
   7755	                continue;
   7756	            if (!selector_matches(sel, node))
   7757	                continue;
   7758	            if (sel->specificity > best)
   7759	                best = sel->specificity;
   7760	        }
  ```

- **L7843–7848** · `for` · 6 行 · 嵌套0 · 函数 `hpe_css_style_custom_value`

  ```c
   7843	    for (i = 0; i < style->custom_count; i++) {
   7844	        if (!strcmp(style->custom[i].name, name)) {
   7845	            snprintf(out, n, "%s", style->custom[i].value);
   7846	            return 1;
   7847	        }
   7848	    }
  ```

- **L7974–8002** · `while` · 29 行 · 嵌套0 · 函数 `hpe_css_inline_set`

  ```c
   7974	        while (*p) {
   7975	            const char *semi = strchr(p, ';');
   7976	            const char *end = semi ? semi : p + strlen(p);
   7977	            const char *colon = (const char *)memchr(p, ':', (size_t)(end - p));
   7978	            if (colon && colon > p) {
   7979	                char name[64] = {0};
   7980	                size_t nlen = (size_t)(colon - p);
   7981	                size_t i = 0;
   7982	                if (nlen >= sizeof(name))
   7983	                    nlen = sizeof(name) - 1;
   7984	                for (i = 0; i < nlen; i++)
   7985	                    name[i] = (char)hpe_ascii_lower((unsigned char)p[i]);
   7986	                name[nlen] = '\0';
   7987	                if (strcmp(name, prop) == 0) {
   7988	                    if (!replaced && value && *value)
   7989	                        inline_append(out, sizeof(out), &olen, "%s: %s; ", prop, value);
   7990	                    replaced = 1;
   7991	                } else {
   7992	                    char pair[512];
   7993	                    size_t plen = (size_t)(end - p);
   7994	                    if (plen >= sizeof(pair))
   7995	                        plen = sizeof(pair) - 1;
   7996	                    memcpy(pair, p, plen);
   7997	                    pair[plen] = '\0';
   7998	                    inline_append(out, sizeof(out), &olen, "%s; ", hpe_trim(pair));
   7999	                }
   8000	            }
   8001	            p = semi ? semi + 1 : end;
   8002	        }
  ```

- **L7984–7985** · `for` · 2 行 · 嵌套1 · 函数 `hpe_css_inline_set`

  ```c
   7984	                for (i = 0; i < nlen; i++)
   7985	                    name[i] = (char)hpe_ascii_lower((unsigned char)p[i]);
  ```

- **L8034–8059** · `while` · 26 行 · 嵌套0 · 函数 `hpe_css_inline_get`

  ```c
   8034	        while (*p) {
   8035	            const char *semi = strchr(p, ';');
   8036	            const char *end = semi ? semi : p + strlen(p);
   8037	            const char *colon = (const char *)memchr(p, ':', (size_t)(end - p));
   8038	            if (colon && colon > p) {
   8039	                char name[64] = {0};
   8040	                size_t nlen = (size_t)(colon - p);
   8041	                size_t i = 0;
   8042	                if (nlen >= sizeof(name))
   8043	                    nlen = sizeof(name) - 1;
   8044	                for (i = 0; i < nlen; i++)
   8045	                    name[i] = (char)hpe_ascii_lower((unsigned char)p[i]);
   8046	                name[nlen] = '\0';
   8047	                if (strcmp(name, prop) == 0) {
   8048	                    char val[512] = {0};
   8049	                    size_t vlen = (size_t)(end - colon - 1);
   8050	                    if (vlen >= sizeof(val))
   8051	                        vlen = sizeof(val) - 1;
   8052	                    memcpy(val, colon + 1, vlen);
   8053	                    val[vlen] = '\0';
   8054	                    snprintf(out, out_size, "%s", hpe_trim(val));
   8055	                    return 1;
   8056	                }
   8057	            }
   8058	            p = semi ? semi + 1 : end;
   8059	        }
  ```

- **L8044–8045** · `for` · 2 行 · 嵌套1 · 函数 `hpe_css_inline_get`

  ```c
   8044	                for (i = 0; i < nlen; i++)
   8045	                    name[i] = (char)hpe_ascii_lower((unsigned char)p[i]);
  ```


### layout 布局（133 个）

#### `src/layout/hpe_layout.c`（133 个）

- **L59–60** · `for` · 2 行 · 嵌套0 · 函数 `abspos_flush`

  ```c
     59	    for (i = 0; i < ctx->abspos_count; i++)
     60	        layout_abspos(ctx, ctx->abspos[i]);
  ```

- **L208–209** · `for` · 2 行 · 嵌套0 · 函数 `resolve_margins`

  ```c
    208	    for (i = 0; i < 4; i++)
    209	        m[i] = margin_px(ctx, st, st->margin[i], base);
  ```

- **L278–279** · `for` · 2 行 · 嵌套0 · 函数 `box_shift`

  ```c
    278	    for (i = 0; i < box->line_count; i++)
    279	        box->lines[i].y += dy;
  ```

- **L280–281** · `for` · 2 行 · 嵌套0 · 函数 `box_shift`

  ```c
    280	    for (c = box->first_child; c; c = c->next)
    281	        box_shift(c, dx, dy);
  ```

- **L667–687** · `for` · 21 行 · 嵌套0 · 函数 `build_children`

  ```c
    667	    for (child = node->first_child; child; child = child->next_sibling) {
    668	        HpeBox *cb = NULL;
    669	        /* a closed <details> exposes only its <summary> / 关闭的 details 只呈现 summary */
    670	        if (closed_details && !(child->tag && !strcmp(child->tag, "summary")))
    671	            continue;
    672	        if (child->type == HPE_NODE_ELEMENT) {
    673	            cb = build_element(child, sheet, style);
    674	        } else if (child->type == HPE_NODE_TEXT) {
    675	            if (child->text && child->text[0]) {
    676	                HpeStyle tstyle = {0};
    677	                hpe_css_compute(sheet, NULL, style, &tstyle);
    678	                cb = box_new(HPE_BOX_TEXT);
    679	                cb->node = child;
    680	                cb->style = tstyle;
    681	                cb->text = child->text;
    682	                cb->text_len = (int)strlen(child->text);
    683	            }
    684	        }
    685	        if (cb)
    686	            box_append(box, cb);
    687	    }
  ```

- **L856–857** · `for` · 2 行 · 嵌套0 · 函数 `collect_inline`

  ```c
    856	    for (child = box->first_child; child; child = child->next)
    857	        collect_inline(ctx, child, inner_w, para);
  ```

- **L938–946** · `for` · 9 行 · 嵌套0 · 函数 `band_edges`

  ```c
    938	    for (i = 0; i < band->count; i++) {
    939	        HpeFloatBox *f = &band->items[i];
    940	        if (f->bottom <= y0 || f->top >= y1)
    941	            continue;
    942	        if (f->side == HPE_FLOAT_LEFT && f->right > L)
    943	            L = f->right;
    944	        if (f->side == HPE_FLOAT_RIGHT && f->left < R)
    945	            R = f->left;
    946	    }
  ```

- **L1013–1025** · `while` · 13 行 · 嵌套0 · 函数 `band_edges_inherited`

  ```c
   1013	    while (b) {
   1014	        if (b->floats.count > 0) {
   1015	            float l = 0, r = 0;
   1016	            band_edges(&b->floats, b->content_box.x, b->content_box.w, y0, y1, &l, &r);
   1017	            if (l > L)
   1018	                L = l;
   1019	            if (r < R)
   1020	                R = r;
   1021	        }
   1022	        if (establishes_bfc(b))
   1023	            break; /* any BFC boundary stops the inherited float avoidance */
   1024	        b = b->parent;
   1025	    }
  ```

- **L1053–1073** · `for` · 21 行 · 嵌套0 · 函数 `line_measure`

  ```c
   1053	    for (r = 0; r < line->run_count; r++) {
   1054	        HpeTextRun *run = &line->runs[r];
   1055	        float run_base = 0;
   1056	        if (run->atomic) {
   1057	            run_base = run->ascent; /* baseline at the box bottom */
   1058	        } else {
   1059	            float extra;
   1060	            if (!run->font)
   1061	                continue;
   1062	            extra = run->line_height - (run->ascent + run->descent);
   1063	            if (extra < 0.0f)
   1064	                extra = 0.0f;
   1065	            run_base = run->ascent + extra * 0.5f;
   1066	        }
   1067	        if (run->line_height > height)
   1068	            height = run->line_height;
   1069	        if (run_base > baseline)
   1070	            baseline = run_base;
   1071	        if (run->x + run->width > width)
   1072	            width = run->x + run->width;
   1073	    }
  ```

- **L1092–1117** · `for` · 26 行 · 嵌套0 · 函数 `line_place_atomics`

  ```c
   1092	    for (r = 0; r < line->run_count; r++) {
   1093	        HpeTextRun *run = &line->runs[r];
   1094	        HpeBox *ab = NULL;
   1095	        float bx = 0, by = 0;
   1096	        if (!run->atomic)
   1097	            continue;
   1098	        ab = run->atomic;
   1099	        bx = block->content_box.x + run->x + margin_px(ctx, &ab->style, ab->style.margin[3], inner_w);
   1100	        switch (ab->style.vertical_align) {
   1101	        case HPE_VALIGN_TOP:
   1102	        case HPE_VALIGN_TEXT_TOP:
   1103	            by = line->y;
   1104	            break;
   1105	        case HPE_VALIGN_BOTTOM:
   1106	        case HPE_VALIGN_TEXT_BOTTOM:
   1107	            by = line->y + line->height - ab->border_box.h;
   1108	            break;
   1109	        case HPE_VALIGN_MIDDLE:
   1110	            by = line->y + (line->height - ab->border_box.h) * 0.5f;
   1111	            break;
   1112	        default: /* baseline */
   1113	            by = line->y + line->baseline - ab->border_box.h;
   1114	            break;
   1115	        }
   1116	        box_shift(ab, bx - ab->border_box.x, by - ab->border_box.y);
   1117	    }
  ```

- **L1165–1166** · `for` · 2 行 · 嵌套0 · 函数 `finalize_line`

  ```c
   1165	        for (r = 0; r < line->run_count; r++)
   1166	            line->runs[r].x += offset;
  ```

- **L1167–1170** · `for` · 4 行 · 嵌套0 · 函数 `finalize_line`

  ```c
   1167	        for (r = 0; r < line->frag_count; r++) {
   1168	            line->frags[r].x0 += offset;
   1169	            line->frags[r].x1 += offset;
   1170	        }
  ```

- **L1227–1232** · `for` · 6 行 · 嵌套0 · 函数 `para_open_line`

  ```c
   1227	    for (i = 0; i < ps->open_n; i++) {
   1228	        if (ps->open_started[i])
   1229	            ps->open_x0[i] = ps->x;
   1230	        else
   1231	            ps->open_x0[i] = ps->x - ps->open_carry[i];
   1232	    }
  ```

- **L1304–1305** · `while` · 2 行 · 嵌套0 · 函数 `para_inline_close`

  ```c
   1304	    while (i >= 0 && ps->open_b[i] != box)
   1305	        i--;
  ```

- **L1318–1322** · `for` · 5 行 · 嵌套0 · 函数 `para_inline_close`

  ```c
   1318	    for (k = i; k < ps->open_n - 1; k++) {
   1319	        ps->open_b[k] = ps->open_b[k + 1];
   1320	        ps->open_x0[k] = ps->open_x0[k + 1];
   1321	        ps->open_started[k] = ps->open_started[k + 1];
   1322	    }
  ```

- **L1335–1339** · `for` · 5 行 · 嵌套0 · 函数 `para_close_line`

  ```c
   1335	    for (i = 0; i < ps->open_n; i++) {
   1336	        para_frag_push(ps, ps->open_b[i], ps->open_x0[i], ps->x,
   1337	                       ps->open_started[i] ? 0 : 1);
   1338	        ps->open_started[i] = 1;
   1339	    }
  ```

- **L1444–1453** · `while` · 10 行 · 嵌套0 · 函数 `text_measure_cluster`

  ```c
   1444	    while (p < end) {
   1445	        uint32_t c2 = 0;
   1446	        int n2 = hpe_utf8_next(p, &c2);
   1447	        if (n2 <= 0)
   1448	            break;
   1449	        if (c2 == ' ' || c2 == '\n' || c2 == '\r' || c2 == '\t' || c2 == 0x00A0 || is_cjk(c2))
   1450	            break;
   1451	        w += hpe_font_advance(font, c2) + letter_spacing;
   1452	        p += n2;
   1453	    }
  ```

- **L1522–1554** · `while` · 33 行 · 嵌套0 · 函数 `para_place_text` ⚠ 长体33行

  ```c
   1522	    while (p < end) {
   1523	        uint32_t cp = 0;
   1524	        int n = hpe_utf8_next(p, &cp);
   1525	        int is_ws = (cp == ' ' || cp == '\t' || cp == '\r' || cp == 0x00A0);
   1526	        int is_nl = (cp == '\n');
   1527	        const char *chunk = NULL;
   1528	        float chunk_w = 0.0f;
   1529	
   1530	        if (n <= 0)
   1531	            break;
   1532	
   1533	        /* source newlines break the line in pre / pre-wrap / pre-line */
   1534	        if (is_nl && break_nl) {
   1535	            if (ps->line_idx < 0)
   1536	                para_open_line(ps, lh);
   1537	            para_close_line(ps);
   1538	            ps->x = 0.0f;
   1539	            ps->pending_space = 0;
   1540	            p += n;
   1541	            continue;
   1542	        }
   1543	
   1544	        if (is_ws || (is_nl && !break_nl)) {
   1545	            para_place_space(ps, seg, font, preserve, lh, asc, desc, sp, cp);
   1546	            p += n;
   1547	            continue;
   1548	        }
   1549	
   1550	        chunk = p;
   1551	        p = text_measure_cluster(font, p, end, sp.letter, &chunk_w);
   1552	        para_emit_word(ps, seg, font, asc, desc, lh, preserve, wrap, sp, chunk, (int)(p - chunk),
   1553	                       chunk_w);
   1554	    }
  ```

- **L1589–1600** · `for` · 12 行 · 嵌套0 · 函数 `flush_paragraph`

  ```c
   1589	    for (i = 0; i < para->count; i++) {
   1590	        HpeSegment *seg = &para->items[i];
   1591	        if (seg->atomic_box)
   1592	            para_place_atomic(&ps, seg->atomic_box);
   1593	        else if (seg->inline_box)
   1594	            seg->open ? para_inline_open(&ps, seg->inline_box)
   1595	                      : para_inline_close(&ps, seg->inline_box);
   1596	        else if (seg->hard_break)
   1597	            para_hard_break(&ps, seg->style);
   1598	        else
   1599	            para_place_text(&ps, seg);
   1600	    }
  ```

- **L1766–1788** · `while` · 23 行 · 嵌套0 · 函数 `vert_place_text`

  ```c
   1766	    while (p < end) {
   1767	        uint32_t cp = 0;
   1768	        const char *q = NULL;
   1769	        float w = 0.0f;
   1770	        int n = hpe_utf8_next(p, &cp);
   1771	        if (n <= 0)
   1772	            break;
   1773	        if (cp == ' ' || cp == '\n' || cp == '\r' || cp == '\t' || cp == 0x00A0u) {
   1774	            vs->pending_space = 1;
   1775	            p += n;
   1776	            continue;
   1777	        }
   1778	        q = text_measure_cluster(font, p, end, letter, &w);
   1779	        if (vs->col_idx >= 0 && vs->pen_y + w > vs->inner_h + 0.5f)
   1780	            vert_col_close(vs);
   1781	        if (vs->pending_space && vs->pen_y > 0.0f)
   1782	            vs->pen_y += space_adv;
   1783	        vs->pending_space = 0;
   1784	        line_add_run(vs->block, vert_col_open(vs), p, (int)(q - p), seg->style, font, vs->pen_y,
   1785	                     w, 0.0f, 0.0f, vs->col_w);
   1786	        vs->pen_y += w;
   1787	        p = q;
   1788	    }
  ```

- **L1817–1827** · `for` · 11 行 · 嵌套0 · 函数 `vert_flush`

  ```c
   1817	    for (i = 0; i < para->count; i++) {
   1818	        HpeSegment *seg = &para->items[i];
   1819	        if (seg->atomic_box)
   1820	            vert_place_atomic(&vs, seg->atomic_box);
   1821	        else if (seg->inline_box)
   1822	            continue; /* inline backgrounds unsupported in vertical text */
   1823	        else if (seg->hard_break)
   1824	            vert_col_close(&vs);
   1825	        else
   1826	            vert_place_text(&vs, seg);
   1827	    }
  ```

- **L1874–1888** · `for` · 15 行 · 嵌套0 · 函数 `vert_columns_finalize`

  ```c
   1874	    for (i = 0; i < box->line_count; i++) {
   1875	        HpeLine *ln = &box->lines[i];
   1876	        ln->col_x = rl ? base - ln->col_x - ln->width : ln->col_x;
   1877	        for (r = 0; r < ln->run_count; r++) {
   1878	            HpeTextRun *run = &ln->runs[r];
   1879	            HpeBox *ab = NULL;
   1880	            float bx = 0, by = 0;
   1881	            if (!run->atomic)
   1882	                continue;
   1883	            ab = run->atomic;
   1884	            bx = box->content_box.x + ln->col_x + (ln->width - ab->border_box.w) * 0.5f;
   1885	            by = box->content_box.y + run->x;
   1886	            box_shift(ab, bx - ab->border_box.x, by - ab->border_box.y);
   1887	        }
   1888	    }
  ```

- **L1877–1887** · `for` · 11 行 · 嵌套1 · 函数 `vert_columns_finalize`

  ```c
   1877	        for (r = 0; r < ln->run_count; r++) {
   1878	            HpeTextRun *run = &ln->runs[r];
   1879	            HpeBox *ab = NULL;
   1880	            float bx = 0, by = 0;
   1881	            if (!run->atomic)
   1882	                continue;
   1883	            ab = run->atomic;
   1884	            bx = box->content_box.x + ln->col_x + (ln->width - ab->border_box.w) * 0.5f;
   1885	            by = box->content_box.y + run->x;
   1886	            box_shift(ab, bx - ab->border_box.x, by - ab->border_box.y);
   1887	        }
  ```

- **L1907–1911** · `for` · 5 行 · 嵌套0 · 函数 `vert_children_place`

  ```c
   1907	    for (i = 0; i < count; i++) {
   1908	        float left = rl ? base - kids[i].prefix - kids[i].extent : kids[i].prefix;
   1909	        layout_block(ctx, kids[i].child, box->content_box.x + left, box->content_box.y, inner_w,
   1910	                     inner_h);
   1911	    }
  ```

- **L1956–1966** · `for` · 11 行 · 嵌套0 · 函数 `layout_vertical_block`

  ```c
   1956	    for (child = box->first_child; child; child = child->next) {
   1957	        if (child->style.float_side != HPE_FLOAT_NONE || child->style.position == HPE_POS_ABSOLUTE ||
   1958	            child->style.position == HPE_POS_FIXED)
   1959	            continue;
   1960	        if (child->kind == HPE_BOX_BLOCK) {
   1961	            vert_flush(ctx, box, &para, inner_h, col_w, &used);
   1962	            vert_child_measure(ctx, child, inner_w, inner_h, &used, &kids, &kid_count, &kid_cap);
   1963	        } else {
   1964	            collect_inline(ctx, child, inner_w, &para);
   1965	        }
   1966	    }
  ```

- **L2206–2208** · `for` · 3 行 · 嵌套0 · 函数 `measure_preferred_w`

  ```c
   2206	        for (i = 0; i < box->line_count; i++)
   2207	            if (box->lines[i].width > content_w)
   2208	                content_w = box->lines[i].width;
  ```

- **L2211–2217** · `for` · 7 行 · 嵌套0 · 函数 `measure_preferred_w`

  ```c
   2211	            for (c = box->first_child; c; c = c->next) {
   2212	                if (c->kind == HPE_BOX_BLOCK || c->kind == HPE_BOX_INLINE_BLOCK) {
   2213	                    float cw = c->border_box.x + c->border_box.w - box->content_box.x;
   2214	                    if (cw > content_w)
   2215	                        content_w = cw;
   2216	                }
   2217	            }
  ```

- **L2238–2242** · `while` · 5 行 · 嵌套0 · 函数 `find_containing_block`

  ```c
   2238	    while (p) {
   2239	        if (p->style.position != HPE_POS_STATIC)
   2240	            return p->pad_box;
   2241	        p = p->parent;
   2242	    }
  ```

- **L2437–2444** · `for` · 8 行 · 嵌套0 · 函数 `float_clear_offset`

  ```c
   2437	    for (i = 0; i < band->count; i++) {
   2438	        HpeFloatBox *f = &band->items[i];
   2439	        int hit = (clear_side == HPE_CLEAR_BOTH) ||
   2440	                  (clear_side == HPE_CLEAR_LEFT && f->side == HPE_FLOAT_LEFT) ||
   2441	                  (clear_side == HPE_CLEAR_RIGHT && f->side == HPE_FLOAT_RIGHT);
   2442	        if (hit && f->bottom > y)
   2443	            y = f->bottom;
   2444	    }
  ```

- **L2461–2465** · `for` · 5 行 · 嵌套0 · 函数 `float_dodge_below`

  ```c
   2461	    for (i = 0; i < band->count; i++) {
   2462	        HpeFloatBox *f = &band->items[i];
   2463	        if (f->bottom > y && f->top < y + h && f->bottom > next)
   2464	            next = f->bottom;
   2465	    }
  ```

- **L2497–2517** · `for` · 21 行 · 嵌套0 · 函数 `place_float` ⚠ 无界循环

  ```c
   2497	    for (;;) {
   2498	        float L = 0, R = 0, x = 0, next = 0;
   2499	        band_edges_inherited(container, y, y + h, &L, &R);
   2500	        if (R - L >= w - 0.5f || band->count == 0) {
   2501	            x = (st->float_side == HPE_FLOAT_RIGHT) ? R - w : L;
   2502	            if (x < container->content_box.x)
   2503	                x = container->content_box.x;
   2504	            float_band_push(band, fbox, y, y + h, x, x + w, st->float_side);
   2505	            box_shift(fbox, x + mL - fbox->border_box.x, y + mT - fbox->border_box.y);
   2506	            return;
   2507	        }
   2508	        /* does not fit beside the current floats: retry below the lowest one */
   2509	        next = float_dodge_below(band, y, h);
   2510	        if (next < 0.0f) {
   2511	            /* floats ended above: nothing more to dodge (container-wide box) */
   2512	            float_band_push(band, fbox, y, y + h, L, L + w, st->float_side);
   2513	            box_shift(fbox, L + mL - fbox->border_box.x, y + mT - fbox->border_box.y);
   2514	            return;
   2515	        }
   2516	        y = next;
   2517	    }
  ```

- **L2601–2609** · `for` · 9 行 · 嵌套0 · 函数 `flex_sort_items`

  ```c
   2601	    for (i = 1; i < n; i++) {
   2602	        FlexItem key = items[i];
   2603	        j = i - 1;
   2604	        while (j >= 0 && items[j].order > key.order) {
   2605	            items[j + 1] = items[j];
   2606	            j--;
   2607	        }
   2608	        items[j + 1] = key;
   2609	    }
  ```

- **L2604–2607** · `while` · 4 行 · 嵌套1 · 函数 `flex_sort_items`

  ```c
   2604	        while (j >= 0 && items[j].order > key.order) {
   2605	            items[j + 1] = items[j];
   2606	            j--;
   2607	        }
  ```

- **L2701–2724** · `for` · 24 行 · 嵌套0 · 函数 `flex_collect_items`

  ```c
   2701	    for (child = box->first_child; child; child = child->next) {
   2702	        HpeStyle *cs = &child->style;
   2703	        FlexItem *it = NULL;
   2704	        if (cs->position == HPE_POS_ABSOLUTE || cs->position == HPE_POS_FIXED)
   2705	            continue; /* out of flow: positioned against the containing block later */
   2706	        if (child->kind != HPE_BOX_BLOCK && child->kind != HPE_BOX_INLINE_BLOCK)
   2707	            continue; /* inline/text children would need anonymous flex items */
   2708	        items = (FlexItem *)hpe_grow(items, &cap, (size_t)n + 1, sizeof(FlexItem));
   2709	        it = &items[n++];
   2710	        memset(it, 0, sizeof(*it));
   2711	        it->box = child;
   2712	        it->auto_ml = cs->margin[3].unit == HPE_LEN_AUTO;
   2713	        it->auto_mr = cs->margin[1].unit == HPE_LEN_AUTO;
   2714	        it->m[0] = margin_px(ctx, cs, cs->margin[0], inner_w);
   2715	        it->m[1] = margin_px(ctx, cs, cs->margin[1], inner_w);
   2716	        it->m[2] = margin_px(ctx, cs, cs->margin[2], inner_w);
   2717	        it->m[3] = margin_px(ctx, cs, cs->margin[3], inner_w);
   2718	        it->grow = cs->flex_grow > 0.0f ? cs->flex_grow : 0.0f;
   2719	        it->shrink = cs->flex_shrink;
   2720	        it->order = cs->order;
   2721	        it->basis = flex_item_basis(ctx, child, inner_w);
   2722	        it->w = it->basis;
   2723	        it->outer_main = it->w + it->m[1] + it->m[3];
   2724	    }
  ```

- **L2744–2755** · `for` · 12 行 · 嵌套0 · 函数 `flex_row_absorb_automargins`

  ```c
   2744	    for (i = 0; i < n; i++) {
   2745	        /* the resolved value has to reach the item's own layout pass, which
   2746	         * resolves `auto` margins to zero on its own */
   2747	        if (items[i].auto_ml) {
   2748	            items[i].m[3] = share;
   2749	            items[i].box->style.margin[3] = hpe_len_px(share);
   2750	        }
   2751	        if (items[i].auto_mr) {
   2752	            items[i].m[1] = share;
   2753	            items[i].box->style.margin[1] = hpe_len_px(share);
   2754	        }
   2755	    }
  ```

- **L2771–2778** · `for` · 8 行 · 嵌套0 · 函数 `flex_row_apply_shrink`

  ```c
   2771	    for (i = 0; i < n; i++) {
   2772	        float scaled = items[i].shrink * items[i].basis;
   2773	        if (scaled > 0.0f) {
   2774	            items[i].w += free_space * scaled / shrink_sum;
   2775	            if (items[i].w < 0.0f)
   2776	                items[i].w = 0.0f;
   2777	        }
   2778	    }
  ```

- **L2808–2811** · `for` · 4 行 · 嵌套0 · 函数 `flex_row_free_space`

  ```c
   2808	        for (i = 0; i < n; i++) {
   2809	            if (items[i].grow > 0.0f)
   2810	                items[i].w += free_space * items[i].grow / grow_sum;
   2811	        }
  ```

- **L2853–2872** · `while` · 20 行 · 嵌套0 · 函数 `flex_build_lines`

  ```c
   2853	    while (i < n) {
   2854	        int j = i;
   2855	        float sum = 0.0f;
   2856	        while (j < n) {
   2857	            float cand = (j == i) ? items[j].outer_main : sum + gap + items[j].outer_main;
   2858	            if (wrap && j > i && limit > 0.0f && cand > limit)
   2859	                break;
   2860	            sum = cand;
   2861	            j++;
   2862	        }
   2863	        lines = (FlexLine *)hpe_grow(lines, &cap, (size_t)nl + 1, sizeof(FlexLine));
   2864	        lines[nl].start = i;
   2865	        lines[nl].count = j - i;
   2866	        lines[nl].main = sum;
   2867	        lines[nl].cross = 0.0f;
   2868	        lines[nl].lead = 0.0f;
   2869	        lines[nl].extra = 0.0f;
   2870	        nl++;
   2871	        i = j;
   2872	    }
  ```

- **L2856–2862** · `while` · 7 行 · 嵌套1 · 函数 `flex_build_lines`

  ```c
   2856	        while (j < n) {
   2857	            float cand = (j == i) ? items[j].outer_main : sum + gap + items[j].outer_main;
   2858	            if (wrap && j > i && limit > 0.0f && cand > limit)
   2859	                break;
   2860	            sum = cand;
   2861	            j++;
   2862	        }
  ```

- **L2927–2934** · `for` · 8 行 · 嵌套0 · 函数 `flex_line_baseline`

  ```c
   2927	    for (i = 0; i < line->count; i++) {
   2928	        const FlexItem *it = &items[line->start + i];
   2929	        if (flex_effective_align(st, &it->box->style) == HPE_ALIGN_ITEMS_BASELINE) {
   2930	            float bl = flex_item_baseline(it);
   2931	            if (bl > max_baseline)
   2932	                max_baseline = bl;
   2933	        }
   2934	    }
  ```

- **L2965–2977** · `for` · 13 行 · 嵌套0 · 函数 `flex_row_stretch_line`

  ```c
   2965	    for (k = 0; k < ln->count; k++) {
   2966	        FlexItem *it = &items[ln->start + k];
   2967	        int align = flex_effective_align(st, &it->box->style);
   2968	        if (it->box->style.height.unit == HPE_LEN_AUTO && align == HPE_ALIGN_ITEMS_STRETCH) {
   2969	            float target = ln->cross - it->m[0] - it->m[2];
   2970	            if (target > it->box->border_box.h) {
   2971	                it->box->border_box.h = target;
   2972	                it->box->content_box.h = target;
   2973	                it->box->pad_box.h = target;
   2974	            }
   2975	            it->outer_h = ln->cross;
   2976	        }
   2977	    }
  ```

- **L3003–3008** · `for` · 6 行 · 嵌套0 · 函数 `flex_row_measure_line`

  ```c
   3003	    for (k = 0; k < ln->count; k++) {
   3004	        int id = ln->start + k;
   3005	        grow_sum += items[id].grow;
   3006	        shrink_sum += items[id].shrink * items[id].basis;
   3007	        autos += items[id].auto_ml + items[id].auto_mr;
   3008	    }
  ```

- **L3014–3032** · `for` · 19 行 · 嵌套0 · 函数 `flex_row_measure_line`

  ```c
   3014	    for (k = 0; k < ln->count; k++) {
   3015	        FlexItem *it = &items[ln->start + k];
   3016	        float x = 0;
   3017	        it->outer_main = it->w + it->m[1] + it->m[3];
   3018	        if (reverse) {
   3019	            /* `-reverse` only flips where main-start sits; the items still run
   3020	             * in DOM order, so the first item hugs the right edge */
   3021	            cursor -= it->outer_main;
   3022	            x = cursor;
   3023	            cursor -= st->gap + ln->extra;
   3024	        } else {
   3025	            x = cursor;
   3026	            cursor += it->outer_main + st->gap + ln->extra;
   3027	        }
   3028	        layout_block(ctx, it->box, x, box->content_box.y, it->outer_main, inner_h);
   3029	        it->outer_h = it->m[0] + it->box->border_box.h + it->m[2];
   3030	        if (it->outer_h > ln->cross)
   3031	            ln->cross = it->outer_h;
   3032	    }
  ```

- **L3057–3069** · `for` · 13 行 · 嵌套0 · 函数 `flex_row_place_lines`

  ```c
   3057	    for (li = 0; li < nl; li++) {
   3058	        int idx = wrap_reverse ? (nl - 1 - li) : li;
   3059	        FlexLine *ln = &lines[idx];
   3060	        float base = box->content_box.y;
   3061	        float dyl = cursor_y - base;
   3062	        float bl = flex_line_baseline(st, items, ln);
   3063	        for (k = 0; k < ln->count; k++) {
   3064	            if (dyl != 0.0f)
   3065	                box_shift(items[ln->start + k].box, 0.0f, dyl);
   3066	            flex_place_item(st, &items[ln->start + k], ln->cross, bl);
   3067	        }
   3068	        cursor_y += ln->cross + st->gap;
   3069	    }
  ```

- **L3063–3067** · `for` · 5 行 · 嵌套1 · 函数 `flex_row_place_lines`

  ```c
   3063	        for (k = 0; k < ln->count; k++) {
   3064	            if (dyl != 0.0f)
   3065	                box_shift(items[ln->start + k].box, 0.0f, dyl);
   3066	            flex_place_item(st, &items[ln->start + k], ln->cross, bl);
   3067	        }
  ```

- **L3096–3097** · `for` · 2 行 · 嵌套0 · 函数 `flex_layout_row`

  ```c
   3096	    for (li = 0; li < nl; li++)
   3097	        flex_row_measure_line(ctx, box, &lines[li], items, inner_w, inner_h, own_h, nl);
  ```

- **L3098–3099** · `for` · 2 行 · 嵌套0 · 函数 `flex_layout_row`

  ```c
   3098	    for (li = 0; li < nl; li++)
   3099	        total_cross += lines[li].cross;
  ```

- **L3137–3147** · `for` · 11 行 · 嵌套0 · 函数 `flex_col_resolve_widths`

  ```c
   3137	    for (i = 0; i < n; i++) {
   3138	        FlexItem *it = &items[i];
   3139	        int align = flex_effective_align(st, &it->box->style);
   3140	        float avail = inner_w - it->m[1] - it->m[3];
   3141	        if (avail < 0.0f)
   3142	            avail = 0.0f;
   3143	        if (align == HPE_ALIGN_ITEMS_STRETCH && it->box->style.width.unit == HPE_LEN_AUTO)
   3144	            it->w = avail;
   3145	        else if (it->w > avail)
   3146	            it->w = avail;
   3147	    }
  ```

- **L3165–3171** · `for` · 7 行 · 嵌套0 · 函数 `flex_col_measure_items`

  ```c
   3165	    for (i = 0; i < n; i++) {
   3166	        FlexItem *it = &items[i];
   3167	        layout_block(ctx, it->box, box->content_box.x + it->m[3], box->content_box.y,
   3168	                     it->w + it->m[1] + it->m[3], inner_h);
   3169	        it->outer_h = it->m[0] + it->box->border_box.h + it->m[2];
   3170	        it->outer_main = it->outer_h;
   3171	    }
  ```

- **L3190–3194** · `for` · 5 行 · 嵌套0 · 函数 `flex_col_flex_main`

  ```c
   3190	    for (i = 0; i < n; i++) {
   3191	        total += items[i].outer_main;
   3192	        grow_sum += items[i].grow;
   3193	        shrink_sum += items[i].shrink * items[i].basis;
   3194	    }
  ```

- **L3198–3212** · `for` · 15 行 · 嵌套0 · 函数 `flex_col_flex_main`

  ```c
   3198	    for (i = 0; i < n; i++) {
   3199	        FlexItem *it = &items[i];
   3200	        float delta = 0.0f;
   3201	        if (free_space > 0.0f && grow_sum > 0.0f && it->grow > 0.0f)
   3202	            delta = free_space * it->grow / grow_sum;
   3203	        else if (free_space < 0.0f && shrink_sum > 0.0f && it->shrink > 0.0f)
   3204	            delta = free_space * (it->shrink * it->basis) / shrink_sum;
   3205	        if (delta == 0.0f)
   3206	            continue;
   3207	        it->box->border_box.h += delta;
   3208	        it->box->content_box.h += delta;
   3209	        it->box->pad_box.h += delta;
   3210	        it->outer_h += delta;
   3211	        it->outer_main = it->outer_h;
   3212	    }
  ```

- **L3228–3242** · `for` · 15 行 · 嵌套0 · 函数 `flex_col_line_cross`

  ```c
   3228	    for (li = 0; li < nl; li++) {
   3229	        FlexLine *ln = &lines[li];
   3230	        float max_w = 0.0f;
   3231	        int k = 0;
   3232	        if (inner_w > 0.0f && nl == 1)
   3233	            ln->cross = inner_w;
   3234	        for (k = 0; k < ln->count; k++) {
   3235	            FlexItem *it = &items[ln->start + k];
   3236	            float ow = it->w + it->m[1] + it->m[3];
   3237	            if (ow > max_w)
   3238	                max_w = ow;
   3239	        }
   3240	        if (max_w > ln->cross)
   3241	            ln->cross = max_w;
   3242	    }
  ```

- **L3234–3239** · `for` · 6 行 · 嵌套1 · 函数 `flex_col_line_cross`

  ```c
   3234	        for (k = 0; k < ln->count; k++) {
   3235	            FlexItem *it = &items[ln->start + k];
   3236	            float ow = it->w + it->m[1] + it->m[3];
   3237	            if (ow > max_w)
   3238	                max_w = ow;
   3239	        }
  ```

- **L3257–3268** · `for` · 12 行 · 嵌套0 · 函数 `flex_col_stretch_line`

  ```c
   3257	    for (k = 0; k < ln->count; k++) {
   3258	        FlexItem *it = &items[ln->start + k];
   3259	        if (it->box->style.align_self != HPE_ALIGN_ITEMS_AUTO &&
   3260	            st->align_items != HPE_ALIGN_ITEMS_STRETCH)
   3261	            continue;
   3262	        if (flex_effective_align(st, &it->box->style) == HPE_ALIGN_ITEMS_STRETCH &&
   3263	            it->box->style.width.unit == HPE_LEN_AUTO) {
   3264	            it->w = ln->cross - it->m[1] - it->m[3];
   3265	            if (it->w < 0.0f)
   3266	                it->w = 0.0f;
   3267	        }
   3268	    }
  ```

- **L3305–3329** · `for` · 25 行 · 嵌套0 · 函数 `flex_layout_column`

  ```c
   3305	    for (i = 0; i < nl; i++) {
   3306	        int idx = wrap_reverse ? (nl - 1 - i) : i;
   3307	        FlexLine *ln = &lines[idx];
   3308	        float cursor_y = reverse ? (box->content_box.y + (own_h > 0.0f ? own_h : ln->main))
   3309	                                 : box->content_box.y;
   3310	        flex_col_stretch_line(st, ln, items);
   3311	        for (k = 0; k < ln->count; k++) {
   3312	            FlexItem *it = &items[ln->start + k];
   3313	            int align = flex_effective_align(st, &it->box->style);
   3314	            float dx = flex_cross_offset(align, ln->cross, it->w + it->m[1] + it->m[3]);
   3315	            float y = 0;
   3316	            if (reverse) {
   3317	                cursor_y -= it->outer_main;
   3318	                y = cursor_y;
   3319	                cursor_y -= st->gap;
   3320	            } else {
   3321	                y = cursor_y;
   3322	                cursor_y += it->outer_main + st->gap;
   3323	            }
   3324	            layout_block(ctx, it->box, cursor_x + dx, y, it->w + it->m[1] + it->m[3], inner_h);
   3325	            it->outer_h = it->m[0] + it->box->border_box.h + it->m[2];
   3326	        }
   3327	        cursor_x += ln->cross + st->gap;
   3328	        cross_total += ln->cross + st->gap;
   3329	    }
  ```

- **L3311–3326** · `for` · 16 行 · 嵌套1 · 函数 `flex_layout_column`

  ```c
   3311	        for (k = 0; k < ln->count; k++) {
   3312	            FlexItem *it = &items[ln->start + k];
   3313	            int align = flex_effective_align(st, &it->box->style);
   3314	            float dx = flex_cross_offset(align, ln->cross, it->w + it->m[1] + it->m[3]);
   3315	            float y = 0;
   3316	            if (reverse) {
   3317	                cursor_y -= it->outer_main;
   3318	                y = cursor_y;
   3319	                cursor_y -= st->gap;
   3320	            } else {
   3321	                y = cursor_y;
   3322	                cursor_y += it->outer_main + st->gap;
   3323	            }
   3324	            layout_block(ctx, it->box, cursor_x + dx, y, it->w + it->m[1] + it->m[3], inner_h);
   3325	            it->outer_h = it->m[0] + it->box->border_box.h + it->m[2];
   3326	        }
  ```

- **L3462–3475** · `for` · 14 行 · 嵌套0 · 函数 `grid_resolve_tracks`

  ```c
   3462	    for (i = 0; i < n; i++) {
   3463	        const HpeGridTrack *t = &spec->tracks[i];
   3464	        float w = 0.0f;
   3465	        if (t->kind == 0) /* px */
   3466	            w = t->value;
   3467	        else if (t->kind == 3) /* % */
   3468	            w = avail * t->value / 100.0f;
   3469	        else if (t->kind == 2) /* auto */
   3470	            w = auto_hint ? auto_hint[i] : 0.0f;
   3471	        else /* fr */
   3472	            fr_sum += t->value > 0.0f ? t->value : 1.0f;
   3473	        out[i] = w;
   3474	        used += w;
   3475	    }
  ```

- **L3481–3485** · `for` · 5 行 · 嵌套0 · 函数 `grid_resolve_tracks`

  ```c
   3481	        for (i = 0; i < n; i++) {
   3482	            if (spec->tracks[i].kind == 1)
   3483	                out[i] = free_w * (spec->tracks[i].value > 0.0f ? spec->tracks[i].value : 1.0f) /
   3484	                         fr_sum;
   3485	        }
  ```

- **L3527–3547** · `for` · 21 行 · 嵌套0 · 函数 `grid_collect_items`

  ```c
   3527	    for (child = box->first_child; child && g->n < HPE_GRID_MAX_ITEMS; child = child->next) {
   3528	        HpeStyle *cs = &child->style;
   3529	        GridItem *it = NULL;
   3530	        if (cs->position == HPE_POS_ABSOLUTE || cs->position == HPE_POS_FIXED)
   3531	            continue;
   3532	        /* only block-level children participate; stray inline/text nodes (the
   3533	         * whitespace between the tags) are not grid items */
   3534	        if (child->kind != HPE_BOX_BLOCK && child->kind != HPE_BOX_INLINE_BLOCK)
   3535	            continue;
   3536	        it = &g->items[g->n];
   3537	        it->box = child;
   3538	        it->col = -1;
   3539	        it->row = -1;
   3540	        it->colspan = grid_span_from_lines(cs->grid_col_start, cs->grid_col_end);
   3541	        it->rowspan = grid_span_from_lines(cs->grid_row_start, cs->grid_row_end);
   3542	        if (it->colspan > HPE_GRID_MAX_TRACKS)
   3543	            it->colspan = HPE_GRID_MAX_TRACKS;
   3544	        if (it->rowspan > HPE_GRID_MAX_TRACKS)
   3545	            it->rowspan = HPE_GRID_MAX_TRACKS;
   3546	        g->n++;
   3547	    }
  ```

- **L3567–3568** · `for` · 2 行 · 嵌套0 · 函数 `grid_resolve_ncols`

  ```c
   3567	    for (i = 0; i < g->n; i++)
   3568	        g->ncols += g->items[i].colspan;
  ```

- **L3594–3595** · `for` · 2 行 · 嵌套0 · 函数 `grid_mark_taken`

  ```c
   3594	    for (r = row; r < row + rowspan && r < HPE_GRID_MAX_ROWS; r++)
   3595	        for (c = col; c < col + colspan && c < HPE_GRID_MAX_TRACKS; c++)
  ```

- **L3595–3596** · `for` · 2 行 · 嵌套0 · 函数 `grid_mark_taken`

  ```c
   3595	        for (c = col; c < col + colspan && c < HPE_GRID_MAX_TRACKS; c++)
   3596	            taken[r][c] = 1;
  ```

- **L3673–3695** · `for` · 23 行 · 嵌套0 · 函数 `grid_find_slot` ⚠ 无界循环

  ```c
   3673	    for (;;) {
   3674	        int r = 0, c = 0, ok = 1;
   3675	        cc = it->col >= 0 ? it->col : *cursor_c;
   3676	        rr = it->row >= 0 ? it->row : *cursor_r;
   3677	        if (cc < 0)
   3678	            cc = 0;
   3679	        if (rr < 0)
   3680	            rr = 0;
   3681	        if (cc + it->colspan > g->ncols)
   3682	            ok = 0;
   3683	        if (rr + it->rowspan > HPE_GRID_MAX_ROWS)
   3684	            ok = 0;
   3685	        if (ok) {
   3686	            for (r = rr; r < rr + it->rowspan; r++)
   3687	                for (c = cc; c < cc + it->colspan; c++)
   3688	                    if (taken[r][c])
   3689	                        ok = 0;
   3690	        }
   3691	        if (ok)
   3692	            break;
   3693	        if (grid_slide_cursor(g, it, col_flow, flow_rows, cc, rr, cursor_c, cursor_r))
   3694	            break;
   3695	    }
  ```

- **L3686–3687** · `for` · 2 行 · 嵌套1 · 函数 `grid_find_slot`

  ```c
   3686	            for (r = rr; r < rr + it->rowspan; r++)
   3687	                for (c = cc; c < cc + it->colspan; c++)
  ```

- **L3687–3689** · `for` · 3 行 · 嵌套1 · 函数 `grid_find_slot`

  ```c
   3687	                for (c = cc; c < cc + it->colspan; c++)
   3688	                    if (taken[r][c])
   3689	                        ok = 0;
  ```

- **L3760–3780** · `for` · 21 行 · 嵌套0 · 函数 `grid_autoplace`

  ```c
   3760	    for (i = 0; i < g->n; i++) {
   3761	        HpeStyle *cs = &g->items[i].box->style;
   3762	        int sc = grid_start_cell(cs->grid_col_start);
   3763	        int sr = grid_start_cell(cs->grid_row_start);
   3764	        int cc = 0, rr = 0;
   3765	        if (sc >= 0)
   3766	            g->items[i].col = sc;
   3767	        if (sr >= 0)
   3768	            g->items[i].row = sr;
   3769	        /* an explicit position on both axes needs no scanning */
   3770	        if (g->items[i].col >= 0 && g->items[i].row >= 0) {
   3771	            grid_mark_taken(taken, g->items[i].col, g->items[i].row, g->items[i].colspan,
   3772	                            g->items[i].rowspan);
   3773	            continue;
   3774	        }
   3775	        grid_find_slot(g, &g->items[i], taken, col_flow, flow_rows, &cursor_c, &cursor_r, &cc, &rr);
   3776	        g->items[i].col = cc;
   3777	        g->items[i].row = rr;
   3778	        grid_mark_taken(taken, cc, rr, g->items[i].colspan, g->items[i].rowspan);
   3779	        grid_advance_cursor(g, &g->items[i], col_flow, flow_rows, cc, rr, &cursor_c, &cursor_r);
   3780	    }
  ```

- **L3796–3800** · `for` · 5 行 · 嵌套0 · 函数 `grid_row_tracks`

  ```c
   3796	    for (i = 0; i < g->n; i++) {
   3797	        int end = g->items[i].row + g->items[i].rowspan;
   3798	        if (end > g->nrows)
   3799	            g->nrows = end;
   3800	    }
  ```

- **L3806–3812** · `for` · 7 行 · 嵌套0 · 函数 `grid_row_tracks`

  ```c
   3806	        for (r = 0; r < given; r++) {
   3807	            const HpeGridTrack *t = &st->grid_rows.tracks[r];
   3808	            if (t->kind == 0)
   3809	                g->row_h[r] = t->value;
   3810	            else if (t->kind == 3)
   3811	                g->row_h[r] = g->inner_h * t->value / 100.0f;
   3812	        }
  ```

- **L3828–3829** · `for` · 2 行 · 嵌套0 · 函数 `grid_col_tracks`

  ```c
   3828	    for (c = 0; c < g->ncols; c++)
   3829	        g->auto_hint[c] = 0.0f;
  ```

- **L3830–3837** · `for` · 8 行 · 嵌套0 · 函数 `grid_col_tracks`

  ```c
   3830	    for (i = 0; i < g->n; i++) {
   3831	        float pw = 0;
   3832	        if (g->items[i].col < 0 || g->items[i].colspan != 1)
   3833	            continue;
   3834	        pw = table_cell_pref_w(ctx, g->items[i].box);
   3835	        if (g->items[i].col < HPE_GRID_MAX_TRACKS && pw > g->auto_hint[g->items[i].col])
   3836	            g->auto_hint[g->items[i].col] = pw;
   3837	    }
  ```

- **L3844–3845** · `for` · 2 行 · 嵌套0 · 函数 `grid_col_tracks`

  ```c
   3844	        for (c = 0; c < g->ncols; c++)
   3845	            g->col_w[c] = share > 0.0f ? share : 0.0f;
  ```

- **L3850–3851** · `for` · 2 行 · 嵌套0 · 函数 `grid_col_tracks`

  ```c
   3850	        for (c = st->grid_cols.count; c < g->ncols; c++)
   3851	            g->col_w[c] = extra > 0.0f ? extra : 0.0f;
  ```

- **L3866–3879** · `for` · 14 行 · 嵌套0 · 函数 `grid_measure_rows`

  ```c
   3866	    for (r = 0; r < g->nrows; r++) {
   3867	        for (i = 0; i < g->n; i++) {
   3868	            float cw = 0.0f, h = 0;
   3869	            if (g->items[i].row != r || g->items[i].rowspan != 1)
   3870	                continue;
   3871	            for (k = 0; k < g->items[i].colspan && g->items[i].col + k < g->ncols; k++)
   3872	                cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
   3873	            layout_block(ctx, g->items[i].box, g->x0, g->y0, cw > 0.0f ? cw : g->inner_w,
   3874	                         g->inner_h);
   3875	            h = g->items[i].box->border_box.h;
   3876	            if (h > g->row_h[r])
   3877	                g->row_h[r] = h;
   3878	        }
   3879	    }
  ```

- **L3867–3878** · `for` · 12 行 · 嵌套1 · 函数 `grid_measure_rows`

  ```c
   3867	        for (i = 0; i < g->n; i++) {
   3868	            float cw = 0.0f, h = 0;
   3869	            if (g->items[i].row != r || g->items[i].rowspan != 1)
   3870	                continue;
   3871	            for (k = 0; k < g->items[i].colspan && g->items[i].col + k < g->ncols; k++)
   3872	                cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
   3873	            layout_block(ctx, g->items[i].box, g->x0, g->y0, cw > 0.0f ? cw : g->inner_w,
   3874	                         g->inner_h);
   3875	            h = g->items[i].box->border_box.h;
   3876	            if (h > g->row_h[r])
   3877	                g->row_h[r] = h;
   3878	        }
  ```

- **L3871–3872** · `for` · 2 行 · 嵌套2 · 函数 `grid_measure_rows` ⚠ 嵌套2层

  ```c
   3871	            for (k = 0; k < g->items[i].colspan && g->items[i].col + k < g->ncols; k++)
   3872	                cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
  ```

- **L3880–3898** · `for` · 19 行 · 嵌套0 · 函数 `grid_measure_rows`

  ```c
   3880	    for (i = 0; i < g->n; i++) {
   3881	        float cw = 0.0f, have = 0.0f, need = 0;
   3882	        int last = g->items[i].row + g->items[i].rowspan - 1;
   3883	        if (g->items[i].rowspan <= 1)
   3884	            continue;
   3885	        if (last >= g->nrows)
   3886	            last = g->nrows - 1;
   3887	        for (k = 0; k < g->items[i].colspan && g->items[i].col + k < g->ncols; k++)
   3888	            cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
   3889	        layout_block(ctx, g->items[i].box, g->x0, g->y0, cw > 0.0f ? cw : g->inner_w, g->inner_h);
   3890	        need = g->items[i].box->border_box.h;
   3891	        for (k = g->items[i].row; k <= last; k++)
   3892	            have += g->row_h[k] + (k > g->items[i].row ? g->gap : 0.0f);
   3893	        if (need > have) {
   3894	            float add = (need - have) / (float)(last - g->items[i].row + 1);
   3895	            for (k = g->items[i].row; k <= last; k++)
   3896	                g->row_h[k] += add;
   3897	        }
   3898	    }
  ```

- **L3887–3888** · `for` · 2 行 · 嵌套1 · 函数 `grid_measure_rows`

  ```c
   3887	        for (k = 0; k < g->items[i].colspan && g->items[i].col + k < g->ncols; k++)
   3888	            cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
  ```

- **L3891–3892** · `for` · 2 行 · 嵌套1 · 函数 `grid_measure_rows`

  ```c
   3891	        for (k = g->items[i].row; k <= last; k++)
   3892	            have += g->row_h[k] + (k > g->items[i].row ? g->gap : 0.0f);
  ```

- **L3895–3896** · `for` · 2 行 · 嵌套1 · 函数 `grid_measure_rows`

  ```c
   3895	            for (k = g->items[i].row; k <= last; k++)
   3896	                g->row_h[k] += add;
  ```

- **L3914–3915** · `for` · 2 行 · 嵌套0 · 函数 `grid_align_content`

  ```c
   3914	    for (r = 1; r < g->nrows; r++)
   3915	        g->row_top[r] = g->row_top[r - 1] + g->row_h[r - 1] + g->gap;
  ```

- **L3921–3922** · `for` · 2 行 · 嵌套0 · 函数 `grid_align_content`

  ```c
   3921	        for (r = 0; r < g->nrows; r++)
   3922	            g->row_top[r] += extra * 0.5f;
  ```

- **L3924–3925** · `for` · 2 行 · 嵌套0 · 函数 `grid_align_content`

  ```c
   3924	        for (r = 0; r < g->nrows; r++)
   3925	            g->row_top[r] += extra;
  ```

- **L3928–3929** · `for` · 2 行 · 嵌套0 · 函数 `grid_align_content`

  ```c
   3928	        for (r = 0; r < g->nrows; r++)
   3929	            g->row_top[r] += add * (float)r;
  ```

- **L3932–3933** · `for` · 2 行 · 嵌套0 · 函数 `grid_align_content`

  ```c
   3932	        for (r = 0; r < g->nrows; r++)
   3933	            g->row_top[r] += unit * ((float)r + 0.5f);
  ```

- **L3951–3954** · `for` · 4 行 · 嵌套0 · 函数 `grid_place_items`

  ```c
   3951	    for (c = 0; c < g->ncols; c++) {
   3952	        col_x[c] = x;
   3953	        x += g->col_w[c] + g->gap;
   3954	    }
  ```

- **L3955–3993** · `for` · 39 行 · 嵌套0 · 函数 `grid_place_items` ⚠ 长体39行

  ```c
   3955	    for (i = 0; i < g->n; i++) {
   3956	        float cx = 0, cw = 0.0f, ch = 0;
   3957	        int k = 0, last = g->items[i].row + g->items[i].rowspan - 1;
   3958	        if (g->items[i].col + g->items[i].colspan > g->ncols)
   3959	            g->items[i].colspan = g->ncols - g->items[i].col;
   3960	        if (g->items[i].colspan < 1)
   3961	            g->items[i].colspan = 1;
   3962	        if (last >= g->nrows)
   3963	            last = g->nrows - 1;
   3964	        for (k = 0; k < g->items[i].colspan; k++)
   3965	            cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
   3966	        cx = col_x[g->items[i].col];
   3967	        ch = g->row_top[last] + g->row_h[last] - g->row_top[g->items[i].row];
   3968	        if (ch < 0.0f)
   3969	            ch = 0.0f;
   3970	        layout_block(ctx, g->items[i].box, cx, g->row_top[g->items[i].row], cw,
   3971	                     ch > 0.0f ? ch : g->inner_h);
   3972	        /* justify-items / align-items: stretch by default */
   3973	        if (g->items[i].box->style.width.unit == HPE_LEN_AUTO &&
   3974	            st->justify_items != HPE_ALIGN_ITEMS_CENTER &&
   3975	            st->justify_items != HPE_ALIGN_ITEMS_FLEX_END) {
   3976	            if (cw > g->items[i].box->border_box.w) {
   3977	                float grow = cw - g->items[i].box->border_box.w;
   3978	                g->items[i].box->content_box.w += grow;
   3979	                g->items[i].box->pad_box.w += grow;
   3980	                g->items[i].box->border_box.w += grow;
   3981	            }
   3982	        } else if (st->justify_items == HPE_ALIGN_ITEMS_CENTER) {
   3983	            float dx = (cw - g->items[i].box->border_box.w) * 0.5f;
   3984	            g->items[i].box->content_box.x += dx;
   3985	            g->items[i].box->pad_box.x += dx;
   3986	            g->items[i].box->border_box.x += dx;
   3987	        } else if (st->justify_items == HPE_ALIGN_ITEMS_FLEX_END) {
   3988	            float dx = cw - g->items[i].box->border_box.w;
   3989	            g->items[i].box->content_box.x += dx;
   3990	            g->items[i].box->pad_box.x += dx;
   3991	            g->items[i].box->border_box.x += dx;
   3992	        }
   3993	    }
  ```

- **L3964–3965** · `for` · 2 行 · 嵌套1 · 函数 `grid_place_items`

  ```c
   3964	        for (k = 0; k < g->items[i].colspan; k++)
   3965	            cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
  ```

- **L4083–4092** · `for` · 10 行 · 嵌套0 · 函数 `table_collect_rows`

  ```c
   4083	    for (child = box->first_child; child; child = child->next) {
   4084	        HpeDisplay d = child->style.display;
   4085	        if (d == HPE_DISPLAY_TABLE_ROW) {
   4086	            out->rows = (HpeBox **)hpe_grow(out->rows, &out->cap, (size_t)out->count + 1,
   4087	                                             sizeof(HpeBox *));
   4088	            out->rows[out->count++] = child;
   4089	        } else if (d == HPE_DISPLAY_TABLE_ROW_GROUP) {
   4090	            table_collect_rows(child, out);
   4091	        }
   4092	    }
  ```

- **L4108–4111** · `for` · 4 行 · 嵌套0 · 函数 `table_row_cells`

  ```c
   4108	    for (c = row->first_child; c && n < max; c = c->next) {
   4109	        if (c->style.display == HPE_DISPLAY_TABLE_CELL)
   4110	            out[n++] = c;
   4111	    }
  ```

- **L4129–4132** · `while` · 4 行 · 嵌套0 · 函数 `table_attr_span`

  ```c
   4129	    while (*v >= '0' && *v <= '9') {
   4130	        n = n * 10 + (*v - '0');
   4131	        v++;
   4132	    }
  ```

- **L4160–4161** · `for` · 2 行 · 嵌套0 · 函数 `table_slots_for_row`

  ```c
   4160	    for (k = 0; k < HPE_TABLE_MAX_COLS; k++)
   4161	        used[k] = covered[k] ? 1 : 0;
  ```

- **L4163–4190** · `for` · 28 行 · 嵌套0 · 函数 `table_slots_for_row`

  ```c
   4163	    for (c = 0; c < nc && out->n < HPE_TABLE_MAX_COLS; c++) {
   4164	        TableSlot *s = &out->slots[out->n];
   4165	        int col = 0;
   4166	        int cs = table_attr_span(cells[c], "colspan");
   4167	        if (cs < 1)
   4168	            cs = 1;
   4169	        if (cs > HPE_TABLE_MAX_COLS)
   4170	            cs = HPE_TABLE_MAX_COLS;
   4171	        /* the first column run wide enough for this cell's span */
   4172	        while (col + cs <= HPE_TABLE_MAX_COLS) {
   4173	            int free_run = 1;
   4174	            for (k = 0; k < cs; k++)
   4175	                if (used[col + k])
   4176	                    free_run = 0;
   4177	            if (free_run)
   4178	                break;
   4179	            col++;
   4180	        }
   4181	        if (col + cs > HPE_TABLE_MAX_COLS)
   4182	            col = HPE_TABLE_MAX_COLS - cs;
   4183	        for (k = 0; k < cs; k++)
   4184	            used[col + k] = 1;
   4185	        s->box = cells[c];
   4186	        s->col = col;
   4187	        s->colspan = cs;
   4188	        s->rowspan = table_attr_span(cells[c], "rowspan");
   4189	        out->n++;
   4190	    }
  ```

- **L4172–4180** · `while` · 9 行 · 嵌套1 · 函数 `table_slots_for_row`

  ```c
   4172	        while (col + cs <= HPE_TABLE_MAX_COLS) {
   4173	            int free_run = 1;
   4174	            for (k = 0; k < cs; k++)
   4175	                if (used[col + k])
   4176	                    free_run = 0;
   4177	            if (free_run)
   4178	                break;
   4179	            col++;
   4180	        }
  ```

- **L4174–4176** · `for` · 3 行 · 嵌套2 · 函数 `table_slots_for_row` ⚠ 嵌套2层

  ```c
   4174	            for (k = 0; k < cs; k++)
   4175	                if (used[col + k])
   4176	                    free_run = 0;
  ```

- **L4183–4184** · `for` · 2 行 · 嵌套1 · 函数 `table_slots_for_row`

  ```c
   4183	        for (k = 0; k < cs; k++)
   4184	            used[col + k] = 1;
  ```

- **L4237–4241** · `for` · 5 行 · 嵌套0 · 函数 `table_resolve_cols`

  ```c
   4237	    for (i = 0; i < ncols; i++) {
   4238	        if (cols->w[i] < 0.0f)
   4239	            cols->w[i] = 0.0f;
   4240	        total += cols->w[i];
   4241	    }
  ```

- **L4247–4248** · `for` · 2 行 · 嵌套0 · 函数 `table_resolve_cols`

  ```c
   4247	        for (i = 0; i < ncols; i++)
   4248	            cols->w[i] = share > 0.0f ? share : 0.0f;
  ```

- **L4253–4254** · `for` · 2 行 · 嵌套0 · 函数 `table_resolve_cols`

  ```c
   4253	        for (i = 0; i < ncols; i++)
   4254	            cols->w[i] += cols->w[i] * extra;
  ```

- **L4259–4260** · `for` · 2 行 · 嵌套0 · 函数 `table_resolve_cols`

  ```c
   4259	        for (i = 0; i < ncols; i++)
   4260	            cols->w[i] *= scale;
  ```

- **L4280–4281** · `for` · 2 行 · 嵌套0 · 函数 `table_slots_width`

  ```c
   4280	    for (k = 0; k < s->colspan && s->col + k < ncols; k++)
   4281	        w += cols->w[s->col + k] + (k ? spacing : 0.0f);
  ```

- **L4322–4343** · `for` · 22 行 · 嵌套0 · 函数 `table_place_slots`

  ```c
   4322	    for (r = 0; r < t->rows.count; r++) {
   4323	        unsigned char covered[HPE_TABLE_MAX_COLS] = {0};
   4324	        int k = 0;
   4325	        memset(covered, 0, sizeof(covered));
   4326	        /* mark the columns spanned by rowspans started on earlier rows */
   4327	        for (i = 0; i < r; i++) {
   4328	            int s = 0;
   4329	            for (s = 0; s < t->slots[i].n; s++) {
   4330	                TableSlot *p = &t->slots[i].slots[s];
   4331	                if (p->rowspan > r - i) {
   4332	                    for (k = p->col; k < p->col + p->colspan && k < HPE_TABLE_MAX_COLS; k++)
   4333	                        covered[k] = 1;
   4334	                }
   4335	            }
   4336	        }
   4337	        table_slots_for_row(t->rows.rows[r], &t->slots[r], covered);
   4338	        for (i = 0; i < t->slots[r].n; i++) {
   4339	            int end = t->slots[r].slots[i].col + t->slots[r].slots[i].colspan;
   4340	            if (end > t->ncols)
   4341	                t->ncols = end;
   4342	        }
   4343	    }
  ```

- **L4327–4336** · `for` · 10 行 · 嵌套1 · 函数 `table_place_slots`

  ```c
   4327	        for (i = 0; i < r; i++) {
   4328	            int s = 0;
   4329	            for (s = 0; s < t->slots[i].n; s++) {
   4330	                TableSlot *p = &t->slots[i].slots[s];
   4331	                if (p->rowspan > r - i) {
   4332	                    for (k = p->col; k < p->col + p->colspan && k < HPE_TABLE_MAX_COLS; k++)
   4333	                        covered[k] = 1;
   4334	                }
   4335	            }
   4336	        }
  ```

- **L4329–4335** · `for` · 7 行 · 嵌套2 · 函数 `table_place_slots` ⚠ 嵌套2层

  ```c
   4329	            for (s = 0; s < t->slots[i].n; s++) {
   4330	                TableSlot *p = &t->slots[i].slots[s];
   4331	                if (p->rowspan > r - i) {
   4332	                    for (k = p->col; k < p->col + p->colspan && k < HPE_TABLE_MAX_COLS; k++)
   4333	                        covered[k] = 1;
   4334	                }
   4335	            }
  ```

- **L4332–4333** · `for` · 2 行 · 嵌套3 · 函数 `table_place_slots` ⚠ 嵌套3层

  ```c
   4332	                    for (k = p->col; k < p->col + p->colspan && k < HPE_TABLE_MAX_COLS; k++)
   4333	                        covered[k] = 1;
  ```

- **L4338–4342** · `for` · 5 行 · 嵌套1 · 函数 `table_place_slots`

  ```c
   4338	        for (i = 0; i < t->slots[r].n; i++) {
   4339	            int end = t->slots[r].slots[i].col + t->slots[r].slots[i].colspan;
   4340	            if (end > t->ncols)
   4341	                t->ncols = end;
   4342	        }
  ```

- **L4364–4365** · `for` · 2 行 · 嵌套0 · 函数 `table_col_pref_widths`

  ```c
   4364	    for (c = 0; c < t->ncols; c++)
   4365	        t->cols.w[c] = -1.0f;
  ```

- **L4366–4375** · `for` · 10 行 · 嵌套0 · 函数 `table_col_pref_widths`

  ```c
   4366	    for (r = 0; r < t->rows.count; r++) {
   4367	        for (i = 0; i < t->slots[r].n; i++) {
   4368	            TableSlot *s = &t->slots[r].slots[i];
   4369	            float pw = table_cell_pref_w(ctx, s->box) / (float)s->colspan;
   4370	            int k = 0;
   4371	            for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4372	                if (pw > t->cols.w[s->col + k])
   4373	                    t->cols.w[s->col + k] = pw;
   4374	        }
   4375	    }
  ```

- **L4367–4374** · `for` · 8 行 · 嵌套1 · 函数 `table_col_pref_widths`

  ```c
   4367	        for (i = 0; i < t->slots[r].n; i++) {
   4368	            TableSlot *s = &t->slots[r].slots[i];
   4369	            float pw = table_cell_pref_w(ctx, s->box) / (float)s->colspan;
   4370	            int k = 0;
   4371	            for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4372	                if (pw > t->cols.w[s->col + k])
   4373	                    t->cols.w[s->col + k] = pw;
   4374	        }
  ```

- **L4371–4373** · `for` · 3 行 · 嵌套2 · 函数 `table_col_pref_widths` ⚠ 嵌套2层

  ```c
   4371	            for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4372	                if (pw > t->cols.w[s->col + k])
   4373	                    t->cols.w[s->col + k] = pw;
  ```

- **L4377–4393** · `for` · 17 行 · 嵌套0 · 函数 `table_col_pref_widths`

  ```c
   4377	    for (r = 0; r < t->rows.count; r++) {
   4378	        for (i = 0; i < t->slots[r].n; i++) {
   4379	            TableSlot *s = &t->slots[r].slots[i];
   4380	            float need = 0, have = 0.0f;
   4381	            int k = 0;
   4382	            if (s->colspan <= 1)
   4383	                continue;
   4384	            for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4385	                have += t->cols.w[s->col + k] + (k ? t->spacing : 0.0f);
   4386	            need = table_cell_pref_w(ctx, s->box);
   4387	            if (need > have) {
   4388	                float add = (need - have) / (float)s->colspan;
   4389	                for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4390	                    t->cols.w[s->col + k] += add;
   4391	            }
   4392	        }
   4393	    }
  ```

- **L4378–4392** · `for` · 15 行 · 嵌套1 · 函数 `table_col_pref_widths`

  ```c
   4378	        for (i = 0; i < t->slots[r].n; i++) {
   4379	            TableSlot *s = &t->slots[r].slots[i];
   4380	            float need = 0, have = 0.0f;
   4381	            int k = 0;
   4382	            if (s->colspan <= 1)
   4383	                continue;
   4384	            for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4385	                have += t->cols.w[s->col + k] + (k ? t->spacing : 0.0f);
   4386	            need = table_cell_pref_w(ctx, s->box);
   4387	            if (need > have) {
   4388	                float add = (need - have) / (float)s->colspan;
   4389	                for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4390	                    t->cols.w[s->col + k] += add;
   4391	            }
   4392	        }
  ```

- **L4384–4385** · `for` · 2 行 · 嵌套2 · 函数 `table_col_pref_widths` ⚠ 嵌套2层

  ```c
   4384	            for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4385	                have += t->cols.w[s->col + k] + (k ? t->spacing : 0.0f);
  ```

- **L4389–4390** · `for` · 2 行 · 嵌套2 · 函数 `table_col_pref_widths` ⚠ 嵌套2层

  ```c
   4389	                for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
   4390	                    t->cols.w[s->col + k] += add;
  ```

- **L4409–4419** · `for` · 11 行 · 嵌套0 · 函数 `table_measure_rows`

  ```c
   4409	    for (r = 0; r < t->rows.count; r++) {
   4410	        for (i = 0; i < t->slots[r].n; i++) {
   4411	            TableSlot *s = &t->slots[r].slots[i];
   4412	            float cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
   4413	            if (s->rowspan <= 1) {
   4414	                layout_block(ctx, s->box, 0.0f, 0.0f, cw, t->inner_h);
   4415	                if (s->box->border_box.h > row_h[r])
   4416	                    row_h[r] = s->box->border_box.h;
   4417	            }
   4418	        }
   4419	    }
  ```

- **L4410–4418** · `for` · 9 行 · 嵌套1 · 函数 `table_measure_rows`

  ```c
   4410	        for (i = 0; i < t->slots[r].n; i++) {
   4411	            TableSlot *s = &t->slots[r].slots[i];
   4412	            float cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
   4413	            if (s->rowspan <= 1) {
   4414	                layout_block(ctx, s->box, 0.0f, 0.0f, cw, t->inner_h);
   4415	                if (s->box->border_box.h > row_h[r])
   4416	                    row_h[r] = s->box->border_box.h;
   4417	            }
   4418	        }
  ```

- **L4420–4440** · `for` · 21 行 · 嵌套0 · 函数 `table_measure_rows`

  ```c
   4420	    for (r = 0; r < t->rows.count; r++) {
   4421	        for (i = 0; i < t->slots[r].n; i++) {
   4422	            TableSlot *s = &t->slots[r].slots[i];
   4423	            float cw = 0, have = 0.0f, need = 0;
   4424	            int k = 0, last = r + s->rowspan - 1;
   4425	            if (s->rowspan <= 1)
   4426	                continue;
   4427	            if (last >= t->rows.count)
   4428	                last = t->rows.count - 1;
   4429	            cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
   4430	            layout_block(ctx, s->box, 0.0f, 0.0f, cw, t->inner_h);
   4431	            need = s->box->border_box.h;
   4432	            for (k = r; k <= last; k++)
   4433	                have += row_h[k] + (k > r ? t->spacing_v : 0.0f);
   4434	            if (need > have) {
   4435	                float add = (need - have) / (float)(last - r + 1);
   4436	                for (k = r; k <= last; k++)
   4437	                    row_h[k] += add;
   4438	            }
   4439	        }
   4440	    }
  ```

- **L4421–4439** · `for` · 19 行 · 嵌套1 · 函数 `table_measure_rows`

  ```c
   4421	        for (i = 0; i < t->slots[r].n; i++) {
   4422	            TableSlot *s = &t->slots[r].slots[i];
   4423	            float cw = 0, have = 0.0f, need = 0;
   4424	            int k = 0, last = r + s->rowspan - 1;
   4425	            if (s->rowspan <= 1)
   4426	                continue;
   4427	            if (last >= t->rows.count)
   4428	                last = t->rows.count - 1;
   4429	            cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
   4430	            layout_block(ctx, s->box, 0.0f, 0.0f, cw, t->inner_h);
   4431	            need = s->box->border_box.h;
   4432	            for (k = r; k <= last; k++)
   4433	                have += row_h[k] + (k > r ? t->spacing_v : 0.0f);
   4434	            if (need > have) {
   4435	                float add = (need - have) / (float)(last - r + 1);
   4436	                for (k = r; k <= last; k++)
   4437	                    row_h[k] += add;
   4438	            }
   4439	        }
  ```

- **L4432–4433** · `for` · 2 行 · 嵌套2 · 函数 `table_measure_rows` ⚠ 嵌套2层

  ```c
   4432	            for (k = r; k <= last; k++)
   4433	                have += row_h[k] + (k > r ? t->spacing_v : 0.0f);
  ```

- **L4436–4437** · `for` · 2 行 · 嵌套2 · 函数 `table_measure_rows` ⚠ 嵌套2层

  ```c
   4436	                for (k = r; k <= last; k++)
   4437	                    row_h[k] += add;
  ```

- **L4456–4485** · `for` · 30 行 · 嵌套0 · 函数 `table_place_cells`

  ```c
   4456	    for (r = 0; r < t->rows.count; r++) {
   4457	        for (i = 0; i < t->slots[r].n; i++) {
   4458	            TableSlot *s = &t->slots[r].slots[i];
   4459	            float cx = t->box->content_box.x;
   4460	            float cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
   4461	            int last = r + s->rowspan - 1;
   4462	            float ch = 0;
   4463	            for (c = 0; c < s->col; c++)
   4464	                cx += t->cols.w[c] + t->spacing;
   4465	            if (last >= t->rows.count)
   4466	                last = t->rows.count - 1;
   4467	            ch = row_top[last] + row_h[last] - row_top[r];
   4468	            layout_block(ctx, s->box, cx, row_top[r], cw, ch > 0.0f ? ch : t->inner_h);
   4469	            if (cw > s->box->border_box.w) {
   4470	                float grow = cw - s->box->border_box.w;
   4471	                s->box->content_box.w += grow;
   4472	                s->box->pad_box.w += grow;
   4473	                s->box->border_box.w += grow;
   4474	            }
   4475	            if (s->box->style.height.unit == HPE_LEN_AUTO && ch > 0.0f) {
   4476	                float got = s->box->border_box.h;
   4477	                if (ch > got) {
   4478	                    float grow = ch - got;
   4479	                    s->box->content_box.h += grow;
   4480	                    s->box->pad_box.h += grow;
   4481	                    s->box->border_box.h += grow;
   4482	                }
   4483	            }
   4484	        }
   4485	    }
  ```

- **L4457–4484** · `for` · 28 行 · 嵌套1 · 函数 `table_place_cells`

  ```c
   4457	        for (i = 0; i < t->slots[r].n; i++) {
   4458	            TableSlot *s = &t->slots[r].slots[i];
   4459	            float cx = t->box->content_box.x;
   4460	            float cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
   4461	            int last = r + s->rowspan - 1;
   4462	            float ch = 0;
   4463	            for (c = 0; c < s->col; c++)
   4464	                cx += t->cols.w[c] + t->spacing;
   4465	            if (last >= t->rows.count)
   4466	                last = t->rows.count - 1;
   4467	            ch = row_top[last] + row_h[last] - row_top[r];
   4468	            layout_block(ctx, s->box, cx, row_top[r], cw, ch > 0.0f ? ch : t->inner_h);
   4469	            if (cw > s->box->border_box.w) {
   4470	                float grow = cw - s->box->border_box.w;
   4471	                s->box->content_box.w += grow;
   4472	                s->box->pad_box.w += grow;
   4473	                s->box->border_box.w += grow;
   4474	            }
   4475	            if (s->box->style.height.unit == HPE_LEN_AUTO && ch > 0.0f) {
   4476	                float got = s->box->border_box.h;
   4477	                if (ch > got) {
   4478	                    float grow = ch - got;
   4479	                    s->box->content_box.h += grow;
   4480	                    s->box->pad_box.h += grow;
   4481	                    s->box->border_box.h += grow;
   4482	                }
   4483	            }
   4484	        }
  ```

- **L4463–4464** · `for` · 2 行 · 嵌套2 · 函数 `table_place_cells` ⚠ 嵌套2层

  ```c
   4463	            for (c = 0; c < s->col; c++)
   4464	                cx += t->cols.w[c] + t->spacing;
  ```

- **L4513–4514** · `for` · 2 行 · 嵌套0 · 函数 `table_layout_rows`

  ```c
   4513	    for (r = 1; r < t->rows.count; r++)
   4514	        row_top[r] = row_top[r - 1] + row_h[r - 1] + t->spacing_v;
  ```

- **L4548–4550** · `for` · 3 行 · 嵌套0 · 函数 `layout_table`

  ```c
   4548	    for (caption = box->first_child; caption; caption = caption->next)
   4549	        if (caption->style.display == HPE_DISPLAY_TABLE_CAPTION)
   4550	            break;
  ```

- **L4634–4639** · `for` · 6 行 · 嵌套0 · 函数 `block_reset_lines`

  ```c
   4634	    for (li = 0; li < box->line_count; li++) {
   4635	        if (box->lines[li].runs)
   4636	            hpe_free(box->lines[li].runs);
   4637	        if (box->lines[li].frags)
   4638	            hpe_free(box->lines[li].frags);
   4639	    }
  ```

- **L4896–4897** · `for` · 2 行 · 嵌套0 · 函数 `block_flow_children`

  ```c
   4896	    for (child = box->first_child; child; child = child->next)
   4897	        block_flow_child(ctx, box, child, inner_w, inner_h_base, m, b, no_top_sep, &fl, &para);
  ```

- **L5099–5109** · `for` · 11 行 · 嵌套0 · 函数 `block_position_abspos_children`

  ```c
   5099	    for (child = box->first_child; child; child = child->next) {
   5100	        if (child->kind == HPE_BOX_BLOCK &&
   5101	            (child->style.position == HPE_POS_ABSOLUTE ||
   5102	             child->style.position == HPE_POS_FIXED)) {
   5103	            /* deferred pass: position immediately; normal pass: queue */
   5104	            if (ctx->abspos_fixup)
   5105	                layout_abspos(ctx, child);
   5106	            else
   5107	                abspos_queue(ctx, child);
   5108	        }
   5109	    }
  ```

- **L5139–5143** · `for` · 5 行 · 嵌套0 · 函数 `block_content_height`

  ```c
   5139	    for (fi = 0; fi < box->floats.count; fi++) {
   5140	        float fb = box->floats.items[fi].bottom - box->content_box.y;
   5141	        if (fb > content_h)
   5142	            content_h = fb;
   5143	    }
  ```

- **L5400–5406** · `for` · 7 行 · 嵌套0 · 函数 `rebuild_box_in_place`

  ```c
   5400	    for (c = pbox->first_child; c; c = c->next) {
   5401	        if (c->node == dom) {
   5402	            old = c;
   5403	            break;
   5404	        }
   5405	        ref = c;
   5406	    }
  ```

- **L5419–5421** · `for` · 3 行 · 嵌套0 · 函数 `rebuild_box_in_place`

  ```c
   5419	        for (psib = pdom->first_child; psib && psib != dom; psib = psib->next_sibling)
   5420	            if (psib->box)
   5421	                ref = (HpeBox *)psib->box;
  ```

- **L5551–5552** · `for` · 2 行 · 嵌套0 · 函数 `bind_boxes`

  ```c
   5551	    for (child = box->first_child; child; child = child->next)
   5552	        bind_boxes(child);
  ```

- **L5569–5572** · `for` · 4 行 · 嵌套0 · 函数 `hpe_layout_free`

  ```c
   5569	    for (child = box->first_child; child; child = next) {
   5570	        next = child->next;
   5571	        hpe_layout_free(child);
   5572	    }
  ```

- **L5575–5580** · `for` · 6 行 · 嵌套0 · 函数 `hpe_layout_free`

  ```c
   5575	    for (i = 0; i < box->line_count; i++) {
   5576	        if (box->lines[i].runs)
   5577	            hpe_free(box->lines[i].runs);
   5578	        if (box->lines[i].frags)
   5579	            hpe_free(box->lines[i].frags);
   5580	    }
  ```


### paint 绘制（123 个）

#### `src/paint/hpe_paint.c`（38 个）

- **L87–94** · `while` · 8 行 · 嵌套0 · 函数 `sel_run_x_to`

  ```c
     87	    while (p < end) {
     88	        uint32_t cp = 0;
     89	        int k = hpe_utf8_next(p, &cp);
     90	        if (k <= 0)
     91	            break;
     92	        w += hpe_font_advance(run->font, cp);
     93	        p += k;
     94	    }
  ```

- **L112–116** · `for` · 5 行 · 嵌套0 · 函数 `sel_entry_of_run`

  ```c
    112	    for (i = 0; i < g_sel->count; i++) {
    113	        const HpePaintSelEntry *e = &g_sel->entries[i];
    114	        if (run->text >= e->box->text && run->text + run->len <= e->box->text + e->box->text_len)
    115	            return e;
    116	    }
  ```

- **L146–154** · `for` · 9 行 · 嵌套0 · 函数 `sel_line_fully_selected`

  ```c
    146	    for (r = 0; r < line->run_count; r++) {
    147	        const HpeTextRun *run = &line->runs[r];
    148	        const HpePaintSelEntry *e = NULL;
    149	        if (run->atomic || !run->font || !run->text || run->len <= 0 || sel_is_space_run(run))
    150	            continue;
    151	        e = sel_entry_of_run(run);
    152	        if (!e || e->start > 0 || e->end < e->box->text_len)
    153	            return 0;
    154	    }
  ```

- **L280–282** · `for` · 3 行 · 嵌套0 · 函数 `list_index`

  ```c
    280	    for (sib = box->parent->first_child; sib && sib != box; sib = sib->next)
    281	        if (sib->node && sib->node->tag && !strcmp(sib->node->tag, "li"))
    282	            index++;
  ```

- **L419–449** · `for` · 31 行 · 嵌套0 · 函数 `paint_text_decorations` ⚠ 长体31行

  ```c
    419	    for (i = 0; i < box->line_count; i++) {
    420	        HpeLine *line = &box->lines[i];
    421	        float baseline = snap_y(ctx_dev_y(ctx, line->y + line->baseline, scroll));
    422	        float run_x0 = 1e9f, run_x1 = -1e9f;
    423	        for (r = 0; r < line->run_count; r++) {
    424	            HpeTextRun *run = &line->runs[r];
    425	            float x0 = 0, x1 = 0;
    426	            if (run->atomic || !run->font || run->color.a == 0)
    427	                continue;
    428	            x0 = box->content_box.x + ctx->dev_x + run->x;
    429	            x1 = x0 + run->width;
    430	            if (x0 < run_x0)
    431	                run_x0 = x0;
    432	            if (x1 > run_x1)
    433	                run_x1 = x1;
    434	        }
    435	        if (run_x1 <= run_x0)
    436	            continue;
    437	        if (dec & HPE_TD_UNDERLINE)
    438	            hpe_fill_rect(pm, hpe_rect(run_x0, baseline + 1.0f, run_x1 - run_x0, 1.0f),
    439	                          box->style.color);
    440	        if (dec & HPE_TD_OVERLINE)
    441	            hpe_fill_rect(pm,
    442	                          hpe_rect(run_x0, ctx_dev_y(ctx, line->y, scroll), run_x1 - run_x0, 1.0f),
    443	                          box->style.color);
    444	        if (dec & HPE_TD_LINE_THROUGH)
    445	            hpe_fill_rect(pm,
    446	                          hpe_rect(run_x0, baseline - box->style.font_size * 0.32f,
    447	                                   run_x1 - run_x0, 1.0f),
    448	                          box->style.color);
    449	    }
  ```

- **L423–434** · `for` · 12 行 · 嵌套1 · 函数 `paint_text_decorations`

  ```c
    423	        for (r = 0; r < line->run_count; r++) {
    424	            HpeTextRun *run = &line->runs[r];
    425	            float x0 = 0, x1 = 0;
    426	            if (run->atomic || !run->font || run->color.a == 0)
    427	                continue;
    428	            x0 = box->content_box.x + ctx->dev_x + run->x;
    429	            x1 = x0 + run->width;
    430	            if (x0 < run_x0)
    431	                run_x0 = x0;
    432	            if (x1 > run_x1)
    433	                run_x1 = x1;
    434	        }
  ```

- **L493–507** · `for` · 15 行 · 嵌套0 · 函数 `paint_text_shadow`

  ```c
    493	    for (i = 0; i < box->line_count; i++) {
    494	        HpeLine *line = &box->lines[i];
    495	        float baseline = snap_y(ctx_dev_y(ctx, line->y + line->baseline, scroll));
    496	        for (r = 0; r < line->run_count; r++) {
    497	            HpeTextRun *run = &line->runs[r];
    498	            const HpeTextMask *mask = NULL;
    499	            if (run->atomic || !run->font)
    500	                continue;
    501	            mask = hpe_font_mask(run->font, run->text, run->len);
    502	            if (!mask)
    503	                continue;
    504	            hpe_draw_text_mask(pm, (int)floorf(box->content_box.x + ctx->dev_x + run->x + sh->ox),
    505	                               (int)floorf(baseline + sh->oy), mask, sh->color);
    506	        }
    507	    }
  ```

- **L496–506** · `for` · 11 行 · 嵌套1 · 函数 `paint_text_shadow`

  ```c
    496	        for (r = 0; r < line->run_count; r++) {
    497	            HpeTextRun *run = &line->runs[r];
    498	            const HpeTextMask *mask = NULL;
    499	            if (run->atomic || !run->font)
    500	                continue;
    501	            mask = hpe_font_mask(run->font, run->text, run->len);
    502	            if (!mask)
    503	                continue;
    504	            hpe_draw_text_mask(pm, (int)floorf(box->content_box.x + ctx->dev_x + run->x + sh->ox),
    505	                               (int)floorf(baseline + sh->oy), mask, sh->color);
    506	        }
  ```

- **L688–709** · `for` · 22 行 · 嵌套0 · 函数 `blit_image`

  ```c
    688	    for (py = 0; py < h; py++) {
    689	        /* sample at pixel centres: the destination pixel's centre maps to the
    690	         * source coordinate `sy0 + (y + 0.5) / dh * sh - 0.5` in image pixels */
    691	        float sy = sy0 + (((float)(y0 + py) - dy) + 0.5f) / dh * sh - 0.5f;
    692	        int iy = (int)floorf(sy);
    693	        float fy = sy - (float)iy;
    694	        uint32_t *dst_row = pm->pixels + (size_t)(y0 + py) * (size_t)pm->width + (size_t)x0;
    695	        const uint32_t *row0 = img->pixels + (size_t)clamp_idx(iy, img->height) * (size_t)img->width;
    696	        const uint32_t *row1 =
    697	            img->pixels + (size_t)clamp_idx(iy + 1, img->height) * (size_t)img->width;
    698	
    699	        for (px = 0; px < w; px++) {
    700	            float sx = sx0 + (((float)(x0 + px) - dx) + 0.5f) / dw * sw - 0.5f;
    701	            int ix = (int)floorf(sx);
    702	            float fx = sx - (float)ix;
    703	            float r = 0, g = 0, b = 0, wsum = 0;
    704	
    705	            sample_bilinear(row0, row1, clamp_idx(ix, img->width), clamp_idx(ix + 1, img->width),
    706	                            fx, fy, &r, &g, &b, &wsum);
    707	            blend_pixel(&dst_row[px], r, g, b, wsum);
    708	        }
    709	    }
  ```

- **L699–708** · `for` · 10 行 · 嵌套1 · 函数 `blit_image`

  ```c
    699	        for (px = 0; px < w; px++) {
    700	            float sx = sx0 + (((float)(x0 + px) - dx) + 0.5f) / dw * sw - 0.5f;
    701	            int ix = (int)floorf(sx);
    702	            float fx = sx - (float)ix;
    703	            float r = 0, g = 0, b = 0, wsum = 0;
    704	
    705	            sample_bilinear(row0, row1, clamp_idx(ix, img->width), clamp_idx(ix + 1, img->width),
    706	                            fx, fy, &r, &g, &b, &wsum);
    707	            blend_pixel(&dst_row[px], r, g, b, wsum);
    708	        }
  ```

- **L741–755** · `for` · 15 行 · 嵌套0 · 函数 `paint_canvas_box`

  ```c
    741	    for (py = 0; py < h; py++) {
    742	        int iy = (int)floorf(((float)(y0 + py) - dy + 0.5f) / dh * (float)c->pm.height);
    743	        uint32_t *dst = pm->pixels + (size_t)(y0 + py) * (size_t)pm->width + (size_t)x0;
    744	        if (iy < 0) iy = 0;
    745	        if (iy >= c->pm.height) iy = c->pm.height - 1;
    746	        for (px = 0; px < w; px++) {
    747	            int ix = (int)floorf(((float)(x0 + px) - dx + 0.5f) / dw * (float)c->pm.width);
    748	            uint32_t src = 0;
    749	            if (ix < 0) ix = 0;
    750	            if (ix >= c->pm.width) ix = c->pm.width - 1;
    751	            src = c->pm.pixels[(size_t)iy * (size_t)c->pm.width + (size_t)ix];
    752	            if ((src >> 24) & 0xff)
    753	                dst[px] = src;
    754	        }
    755	    }
  ```

- **L746–754** · `for` · 9 行 · 嵌套1 · 函数 `paint_canvas_box`

  ```c
    746	        for (px = 0; px < w; px++) {
    747	            int ix = (int)floorf(((float)(x0 + px) - dx + 0.5f) / dw * (float)c->pm.width);
    748	            uint32_t src = 0;
    749	            if (ix < 0) ix = 0;
    750	            if (ix >= c->pm.width) ix = c->pm.width - 1;
    751	            src = c->pm.pixels[(size_t)iy * (size_t)c->pm.width + (size_t)ix];
    752	            if ((src >> 24) & 0xff)
    753	                dst[px] = src;
    754	        }
  ```

- **L1054–1062** · `for` · 9 行 · 嵌套0 · 函数 `bg_blit_tiles`

  ```c
   1054	    for (tile_y = 0; tile_y < ny; tile_y++) {
   1055	        for (tile_x = 0; tile_x < nx; tile_x++) {
   1056	            float dx = bb.x + ox + (float)tile_x * w;
   1057	            float dy = bb.y + oy + (float)tile_y * h;
   1058	            if (dx > bb.x + bb.w || dy > bb.y + bb.h)
   1059	                continue;
   1060	            blit_image(pm, img, dx, dy, w, h, 0.0f, 0.0f, (float)img->width, (float)img->height);
   1061	        }
   1062	    }
  ```

- **L1055–1061** · `for` · 7 行 · 嵌套1 · 函数 `bg_blit_tiles`

  ```c
   1055	        for (tile_x = 0; tile_x < nx; tile_x++) {
   1056	            float dx = bb.x + ox + (float)tile_x * w;
   1057	            float dy = bb.y + oy + (float)tile_y * h;
   1058	            if (dx > bb.x + bb.w || dy > bb.y + bb.h)
   1059	                continue;
   1060	            blit_image(pm, img, dx, dy, w, h, 0.0f, 0.0f, (float)img->width, (float)img->height);
   1061	        }
  ```

- **L1134–1137** · `for` · 4 行 · 嵌套0 · 函数 `bg_raster_stops`

  ```c
   1134	    for (i = 0; i < bg->stop_count; i++) {
   1135	        out[i].pos = bg->stops[i].pos;
   1136	        out[i].color = bg->stops[i].color;
   1137	    }
  ```

- **L1268–1269** · `for` · 2 行 · 嵌套0 · 函数 `paint_background`

  ```c
   1268	    for (i = bs->bg_layer_count - 1; i >= 0; i--)
   1269	        paint_extra_layer(pm, bb, radius, &bs->bg_layers[i]);
  ```

- **L1291–1296** · `for` · 6 行 · 嵌套0 · 函数 `paint_borders`

  ```c
   1291	    for (i = 0; i < 4; i++) {
   1292	        if (bs->border_w[i] > maxb)
   1293	            maxb = bs->border_w[i];
   1294	        if (bs->border_w[i] > 0.0f && bs->border_colors[i].a > 0)
   1295	            any = 1;
   1296	    }
  ```

- **L1302–1304** · `for` · 3 行 · 嵌套0 · 函数 `paint_borders`

  ```c
   1302	        for (i = 1; i < 4; i++)
   1303	            if (bs->border_colors[i].a > best.a)
   1304	                best = bs->border_colors[i];
  ```

- **L1393–1432** · `for` · 40 行 · 嵌套0 · 函数 `group_composite` ⚠ 长体40行

  ```c
   1393	    for (py = 0; py < h; py++) {
   1394	        uint32_t *dst_row = pm->pixels + (size_t)(y0 + py) * (size_t)pm->width + (size_t)x0;
   1395	        for (px = 0; px < w; px++) {
   1396	            uint32_t s = 0;
   1397	            uint32_t sa = 0, a = 0, inv = 0, sr = 0, sg = 0, sb = 0, dr = 0, dg = 0, db = 0;
   1398	            if (use_xf) {
   1399	                /* inverse-map the destination pixel back into scratch space */
   1400	                float rx = (float)px - ox, ry = (float)py - oy;
   1401	                float det = xf->a * xf->d - xf->b * xf->c;
   1402	                float ux = 0, uy = 0;
   1403	                int ix = 0, iy = 0;
   1404	                if (fabsf(det) < 1e-9f)
   1405	                    continue;
   1406	                ux = (xf->d * rx - xf->c * ry) / det;
   1407	                uy = (-xf->b * rx + xf->a * ry) / det;
   1408	                ix = (int)floorf(ux + ox);
   1409	                iy = (int)floorf(uy + oy);
   1410	                if (ix < 0 || iy < 0 || ix >= w || iy >= h)
   1411	                    continue;
   1412	                s = scratch->pixels[(size_t)iy * (size_t)w + (size_t)ix];
   1413	            } else {
   1414	                s = scratch->pixels[(size_t)py * (size_t)w + (size_t)px];
   1415	            }
   1416	            sa = (s >> 24) & 0xFFu;
   1417	            if (sa == 0)
   1418	                continue;
   1419	            a = (uint32_t)((float)sa * opacity + 0.5f);
   1420	            if (a == 0)
   1421	                continue;
   1422	            dr = (dst_row[px] >> 16) & 0xFFu;
   1423	            dg = (dst_row[px] >> 8) & 0xFFu;
   1424	            db = dst_row[px] & 0xFFu;
   1425	            sr = (s >> 16) & 0xFFu;
   1426	            sg = (s >> 8) & 0xFFu;
   1427	            sb = s & 0xFFu;
   1428	            inv = 255u - a;
   1429	            dst_row[px] = 0xFF000000u | (((sr * a + dr * inv) / 255u) << 16) |
   1430	                          (((sg * a + dg * inv) / 255u) << 8) | ((sb * a + db * inv) / 255u);
   1431	        }
   1432	    }
  ```

- **L1395–1431** · `for` · 37 行 · 嵌套1 · 函数 `group_composite` ⚠ 长体37行

  ```c
   1395	        for (px = 0; px < w; px++) {
   1396	            uint32_t s = 0;
   1397	            uint32_t sa = 0, a = 0, inv = 0, sr = 0, sg = 0, sb = 0, dr = 0, dg = 0, db = 0;
   1398	            if (use_xf) {
   1399	                /* inverse-map the destination pixel back into scratch space */
   1400	                float rx = (float)px - ox, ry = (float)py - oy;
   1401	                float det = xf->a * xf->d - xf->b * xf->c;
   1402	                float ux = 0, uy = 0;
   1403	                int ix = 0, iy = 0;
   1404	                if (fabsf(det) < 1e-9f)
   1405	                    continue;
   1406	                ux = (xf->d * rx - xf->c * ry) / det;
   1407	                uy = (-xf->b * rx + xf->a * ry) / det;
   1408	                ix = (int)floorf(ux + ox);
   1409	                iy = (int)floorf(uy + oy);
   1410	                if (ix < 0 || iy < 0 || ix >= w || iy >= h)
   1411	                    continue;
   1412	                s = scratch->pixels[(size_t)iy * (size_t)w + (size_t)ix];
   1413	            } else {
   1414	                s = scratch->pixels[(size_t)py * (size_t)w + (size_t)px];
   1415	            }
   1416	            sa = (s >> 24) & 0xFFu;
   1417	            if (sa == 0)
   1418	                continue;
   1419	            a = (uint32_t)((float)sa * opacity + 0.5f);
   1420	            if (a == 0)
   1421	                continue;
   1422	            dr = (dst_row[px] >> 16) & 0xFFu;
   1423	            dg = (dst_row[px] >> 8) & 0xFFu;
   1424	            db = dst_row[px] & 0xFFu;
   1425	            sr = (s >> 16) & 0xFFu;
   1426	            sg = (s >> 8) & 0xFFu;
   1427	            sb = s & 0xFFu;
   1428	            inv = 255u - a;
   1429	            dst_row[px] = 0xFF000000u | (((sr * a + dr * inv) / 255u) << 16) |
   1430	                          (((sg * a + dg * inv) / 255u) << 8) | ((sb * a + db * inv) / 255u);
   1431	        }
  ```

- **L1518–1531** · `for` · 14 行 · 嵌套0 · 函数 `transform_bounds`

  ```c
   1518	    for (i = 0; i < 4; i++) {
   1519	        /* the transform is about the box's top-left corner */
   1520	        float lx = cx[i] - bb.x, ly = cy[i] - bb.y;
   1521	        float x = bb.x + (xf->a * lx + xf->c * ly + xf->e);
   1522	        float y = bb.y + (xf->b * lx + xf->d * ly + xf->f);
   1523	        if (x < minx)
   1524	            minx = x;
   1525	        if (y < miny)
   1526	            miny = y;
   1527	        if (x > maxx)
   1528	            maxx = x;
   1529	        if (y > maxy)
   1530	            maxy = y;
   1531	    }
  ```

- **L1674–1700** · `while` · 27 行 · 嵌套0 · 函数 `paint_run_emoji`

  ```c
   1674	    while (p < end) {
   1675	        int el = hpe_emoji_seq_len(p, (int)(end - p));
   1676	        HpeGlyphSprite sp = {0};
   1677	        if (el > 0 && hpe_emoji_sprite(hpe_font_size(run->font), p, el, run->color, &sp)) {
   1678	            hpe_emoji_blit(pm, &sp, (int)floorf(x) + sp.left, iy - sp.baseline);
   1679	            {
   1680	                const char *q = p + el;
   1681	                while (p < q) {
   1682	                    uint32_t cp = 0;
   1683	                    int n = hpe_utf8_next(p, &cp);
   1684	                    if (n <= 0)
   1685	                        break;
   1686	                    x += hpe_font_advance(run->font, cp);
   1687	                    p += n;
   1688	                }
   1689	            }
   1690	            continue;
   1691	        }
   1692	        {
   1693	            uint32_t cp;
   1694	            int n = hpe_utf8_next(p, &cp);
   1695	            if (n <= 0)
   1696	                break;
   1697	            x += hpe_font_advance(run->font, cp);
   1698	            p += n;
   1699	        }
   1700	    }
  ```

- **L1681–1688** · `while` · 8 行 · 嵌套1 · 函数 `paint_run_emoji`

  ```c
   1681	                while (p < q) {
   1682	                    uint32_t cp = 0;
   1683	                    int n = hpe_utf8_next(p, &cp);
   1684	                    if (n <= 0)
   1685	                        break;
   1686	                    x += hpe_font_advance(run->font, cp);
   1687	                    p += n;
   1688	                }
  ```

- **L1755–1762** · `for` · 8 行 · 嵌套0 · 函数 `mask_rotate90`

  ```c
   1755	    for (dy = 0; dy < out->height; dy++) {
   1756	        for (dx = 0; dx < out->width; dx++) {
   1757	            int sx = out->width - 1 - dx; /* source column / 源列 */
   1758	            int sy = dy;                  /* source row / 源行 */
   1759	            out->coverage[(size_t)dy * out->width + dx] =
   1760	                src->coverage[(size_t)sy * src->width + sx];
   1761	        }
   1762	    }
  ```

- **L1756–1761** · `for` · 6 行 · 嵌套1 · 函数 `mask_rotate90`

  ```c
   1756	        for (dx = 0; dx < out->width; dx++) {
   1757	            int sx = out->width - 1 - dx; /* source column / 源列 */
   1758	            int sy = dy;                  /* source row / 源行 */
   1759	            out->coverage[(size_t)dy * out->width + dx] =
   1760	                src->coverage[(size_t)sy * src->width + sx];
   1761	        }
  ```

- **L1818–1845** · `for` · 28 行 · 嵌套0 · 函数 `paint_box_line_runs_vertical`

  ```c
   1818	    for (i = 0; i < box->line_count; i++) {
   1819	        HpeLine *line = &box->lines[i];
   1820	        float col_x = box->content_box.x + ctx->dev_x + line->col_x;
   1821	        float col_top = ctx_dev_y(ctx, box->content_box.y, own_scroll);
   1822	        if (col_x + line->width < (float)pm->clip_x0 || col_x > (float)pm->clip_x1)
   1823	            continue;
   1824	        for (r = 0; r < line->run_count; r++) {
   1825	            HpeTextRun *run = &line->runs[r];
   1826	            const char *p = NULL, *end = NULL;
   1827	            float pen_y = 0;
   1828	            /* atomic inline-blocks are painted via their own boxes, not here */
   1829	            if (run->atomic || !run->font || run->color.a == 0 || !run->text)
   1830	                continue;
   1831	            pen_y = col_top + run->x;
   1832	            p = run->text;
   1833	            end = run->text + run->len;
   1834	            while (p < end) {
   1835	                uint32_t cp = 0;
   1836	                int n = hpe_utf8_next(p, &cp);
   1837	                if (n <= 0)
   1838	                    break;
   1839	                paint_vert_glyph(pm, run->font, p, n, vert_upright(cp), col_x, line->width,
   1840	                                 pen_y, run->color);
   1841	                pen_y += hpe_font_advance(run->font, cp);
   1842	                p += n;
   1843	            }
   1844	        }
   1845	    }
  ```

- **L1824–1844** · `for` · 21 行 · 嵌套1 · 函数 `paint_box_line_runs_vertical`

  ```c
   1824	        for (r = 0; r < line->run_count; r++) {
   1825	            HpeTextRun *run = &line->runs[r];
   1826	            const char *p = NULL, *end = NULL;
   1827	            float pen_y = 0;
   1828	            /* atomic inline-blocks are painted via their own boxes, not here */
   1829	            if (run->atomic || !run->font || run->color.a == 0 || !run->text)
   1830	                continue;
   1831	            pen_y = col_top + run->x;
   1832	            p = run->text;
   1833	            end = run->text + run->len;
   1834	            while (p < end) {
   1835	                uint32_t cp = 0;
   1836	                int n = hpe_utf8_next(p, &cp);
   1837	                if (n <= 0)
   1838	                    break;
   1839	                paint_vert_glyph(pm, run->font, p, n, vert_upright(cp), col_x, line->width,
   1840	                                 pen_y, run->color);
   1841	                pen_y += hpe_font_advance(run->font, cp);
   1842	                p += n;
   1843	            }
   1844	        }
  ```

- **L1834–1843** · `while` · 10 行 · 嵌套2 · 函数 `paint_box_line_runs_vertical` ⚠ 嵌套2层

  ```c
   1834	            while (p < end) {
   1835	                uint32_t cp = 0;
   1836	                int n = hpe_utf8_next(p, &cp);
   1837	                if (n <= 0)
   1838	                    break;
   1839	                paint_vert_glyph(pm, run->font, p, n, vert_upright(cp), col_x, line->width,
   1840	                                 pen_y, run->color);
   1841	                pen_y += hpe_font_advance(run->font, cp);
   1842	                p += n;
   1843	            }
  ```

- **L1901–1938** · `for` · 38 行 · 嵌套0 · 函数 `paint_box_line_runs` ⚠ 长体38行

  ```c
   1901	    for (i = 0; i < box->line_count; i++) {
   1902	        HpeLine *line = &box->lines[i];
   1903	        float baseline = snap_y(ctx_dev_y(ctx, line->y + line->baseline, own_scroll));
   1904	        float line_top = snap_y(ctx_dev_y(ctx, line->y, own_scroll));
   1905	        float line_bottom = line_top + line->height;
   1906	        int full = 0, carry = 0;
   1907	
   1908	        if (line_bottom < (float)pm->clip_y0 || line_top > (float)pm->clip_y1)
   1909	            continue;
   1910	
   1911	        full = g_sel ? sel_line_fully_selected(line) : 0;
   1912	        /* a fully selected line highlights edge to edge, Chrome-style */
   1913	        if (full)
   1914	            hpe_fill_rect(pm, hpe_rect(box->content_box.x + ctx->dev_x, line_top,
   1915	                                       box->content_box.w, line->height), HPE_SEL_COLOR);
   1916	        for (r = 0; r < line->run_count; r++) {
   1917	            HpeTextRun *run = &line->runs[r];
   1918	            const HpeTextMask *mask = NULL;
   1919	            float fx = 0;
   1920	            int x = 0, y = 0;
   1921	            /* atomic inline-block runs are painted via child recursion, not here */
   1922	            if (run->atomic || !run->font)
   1923	                continue;
   1924	            fx = box->content_box.x + ctx->dev_x + run->x;
   1925	            x = (int)floorf(fx);
   1926	            y = (int)floorf(baseline);
   1927	            if (run->color.a == 0 || x > pm->clip_x1)
   1928	                continue;
   1929	            carry = paint_line_run_sel(pm, run, fx, line_top, line->height, full, carry);
   1930	            /* sub-pixel positioning: the quantised fractional phase is baked
   1931	             * into the cached mask, so the glyphs keep their AA gradient */
   1932	            mask = hpe_font_mask_phase(run->font, run->text, run->len, fx - (float)x);
   1933	            if (mask)
   1934	                hpe_draw_text_mask(pm, x, y, mask, run->color);
   1935	            /* color emoji live in holes the composed mask left blank */
   1936	            paint_run_emoji(pm, run, fx, baseline);
   1937	        }
   1938	    }
  ```

- **L1916–1937** · `for` · 22 行 · 嵌套1 · 函数 `paint_box_line_runs`

  ```c
   1916	        for (r = 0; r < line->run_count; r++) {
   1917	            HpeTextRun *run = &line->runs[r];
   1918	            const HpeTextMask *mask = NULL;
   1919	            float fx = 0;
   1920	            int x = 0, y = 0;
   1921	            /* atomic inline-block runs are painted via child recursion, not here */
   1922	            if (run->atomic || !run->font)
   1923	                continue;
   1924	            fx = box->content_box.x + ctx->dev_x + run->x;
   1925	            x = (int)floorf(fx);
   1926	            y = (int)floorf(baseline);
   1927	            if (run->color.a == 0 || x > pm->clip_x1)
   1928	                continue;
   1929	            carry = paint_line_run_sel(pm, run, fx, line_top, line->height, full, carry);
   1930	            /* sub-pixel positioning: the quantised fractional phase is baked
   1931	             * into the cached mask, so the glyphs keep their AA gradient */
   1932	            mask = hpe_font_mask_phase(run->font, run->text, run->len, fx - (float)x);
   1933	            if (mask)
   1934	                hpe_draw_text_mask(pm, x, y, mask, run->color);
   1935	            /* color emoji live in holes the composed mask left blank */
   1936	            paint_run_emoji(pm, run, fx, baseline);
   1937	        }
  ```

- **L1970–1973** · `while` · 4 行 · 嵌套0 · 函数 `frag_box_depth`

  ```c
   1970	    while (box->parent) {
   1971	        d++;
   1972	        box = box->parent;
   1973	    }
  ```

- **L1991–2000** · `for` · 10 行 · 嵌套0 · 函数 `paint_frags_sort_by_depth`

  ```c
   1991	    for (i = 1; i < n; i++) {
   1992	        HpeInlineFrag key = frags[i];
   1993	        int kd = frag_box_depth(key.box);
   1994	        j = i - 1;
   1995	        while (j >= 0 && frag_box_depth(frags[j].box) > kd) {
   1996	            frags[j + 1] = frags[j];
   1997	            j--;
   1998	        }
   1999	        frags[j + 1] = key;
   2000	    }
  ```

- **L1995–1998** · `while` · 4 行 · 嵌套1 · 函数 `paint_frags_sort_by_depth`

  ```c
   1995	        while (j >= 0 && frag_box_depth(frags[j].box) > kd) {
   1996	            frags[j + 1] = frags[j];
   1997	            j--;
   1998	        }
  ```

- **L2016–2059** · `for` · 44 行 · 嵌套0 · 函数 `paint_box_inline_frags` ⚠ 长体44行

  ```c
   2016	    for (i = 0; i < box->line_count; i++) {
   2017	        HpeLine *line = &box->lines[i];
   2018	        float line_top = snap_y(ctx_dev_y(ctx, line->y, own_scroll));
   2019	        float line_bottom = line_top + line->height;
   2020	
   2021	        if (line_bottom < (float)pm->clip_y0 || line_top > (float)pm->clip_y1)
   2022	            continue;
   2023	
   2024	        paint_frags_sort_by_depth(line->frags, line->frag_count);
   2025	        for (r = 0; r < line->frag_count; r++) {
   2026	            HpeInlineFrag *fr = &line->frags[r];
   2027	            HpeStyle *bs = &fr->box->style;
   2028	            float base = box->content_box.w;
   2029	            float pT = frag_len_px(bs->padding[0], base), pR = frag_len_px(bs->padding[1], base);
   2030	            float pB = frag_len_px(bs->padding[2], base), pL = frag_len_px(bs->padding[3], base);
   2031	            float bT = bs->border_w[0], bR = bs->border_w[1];
   2032	            float bB = bs->border_w[2], bL = bs->border_w[3];
   2033	            int start = (fr->flags & 1) != 0, end = (fr->flags & 2) != 0;
   2034	            float x0 = box->content_box.x + ctx->dev_x + fr->x0 - (start ? pL + bL : 0.0f);
   2035	            float x1 = box->content_box.x + ctx->dev_x + fr->x1 + (end ? pR + bR : 0.0f);
   2036	            float y0 = ctx_dev_y(ctx, line->y + line->baseline - fr->ascent - pT - bT,
   2037	                                 own_scroll);
   2038	            float y1 = ctx_dev_y(ctx, line->y + line->baseline + fr->descent + pB + bB,
   2039	                                 own_scroll);
   2040	            HpeRect bb = hpe_rect(snap_y(x0), snap_y(y0), snap_y(x1) - snap_y(x0),
   2041	                                  snap_y(y1) - snap_y(y0));
   2042	            int any_b = (bT > 0.0f || bR > 0.0f || bB > 0.0f || bL > 0.0f);
   2043	
   2044	            if (!any_b && bs->background.a == 0)
   2045	                continue;
   2046	            if (bs->background.a > 0)
   2047	                hpe_fill_rect(pm, bb, bs->background);
   2048	            if (bT > 0.0f && bs->border_colors[0].a > 0)
   2049	                hpe_fill_rect(pm, hpe_rect(bb.x, bb.y, bb.w, bT), bs->border_colors[0]);
   2050	            if (bB > 0.0f && bs->border_colors[2].a > 0)
   2051	                hpe_fill_rect(pm, hpe_rect(bb.x, bb.y + bb.h - bB, bb.w, bB),
   2052	                              bs->border_colors[2]);
   2053	            if (start && bL > 0.0f && bs->border_colors[3].a > 0)
   2054	                hpe_fill_rect(pm, hpe_rect(bb.x, bb.y, bL, bb.h), bs->border_colors[3]);
   2055	            if (end && bR > 0.0f && bs->border_colors[1].a > 0)
   2056	                hpe_fill_rect(pm, hpe_rect(bb.x + bb.w - bR, bb.y, bR, bb.h),
   2057	                              bs->border_colors[1]);
   2058	        }
   2059	    }
  ```

- **L2025–2058** · `for` · 34 行 · 嵌套1 · 函数 `paint_box_inline_frags` ⚠ 长体34行

  ```c
   2025	        for (r = 0; r < line->frag_count; r++) {
   2026	            HpeInlineFrag *fr = &line->frags[r];
   2027	            HpeStyle *bs = &fr->box->style;
   2028	            float base = box->content_box.w;
   2029	            float pT = frag_len_px(bs->padding[0], base), pR = frag_len_px(bs->padding[1], base);
   2030	            float pB = frag_len_px(bs->padding[2], base), pL = frag_len_px(bs->padding[3], base);
   2031	            float bT = bs->border_w[0], bR = bs->border_w[1];
   2032	            float bB = bs->border_w[2], bL = bs->border_w[3];
   2033	            int start = (fr->flags & 1) != 0, end = (fr->flags & 2) != 0;
   2034	            float x0 = box->content_box.x + ctx->dev_x + fr->x0 - (start ? pL + bL : 0.0f);
   2035	            float x1 = box->content_box.x + ctx->dev_x + fr->x1 + (end ? pR + bR : 0.0f);
   2036	            float y0 = ctx_dev_y(ctx, line->y + line->baseline - fr->ascent - pT - bT,
   2037	                                 own_scroll);
   2038	            float y1 = ctx_dev_y(ctx, line->y + line->baseline + fr->descent + pB + bB,
   2039	                                 own_scroll);
   2040	            HpeRect bb = hpe_rect(snap_y(x0), snap_y(y0), snap_y(x1) - snap_y(x0),
   2041	                                  snap_y(y1) - snap_y(y0));
   2042	            int any_b = (bT > 0.0f || bR > 0.0f || bB > 0.0f || bL > 0.0f);
   2043	
   2044	            if (!any_b && bs->background.a == 0)
   2045	                continue;
   2046	            if (bs->background.a > 0)
   2047	                hpe_fill_rect(pm, bb, bs->background);
   2048	            if (bT > 0.0f && bs->border_colors[0].a > 0)
   2049	                hpe_fill_rect(pm, hpe_rect(bb.x, bb.y, bb.w, bT), bs->border_colors[0]);
   2050	            if (bB > 0.0f && bs->border_colors[2].a > 0)
   2051	                hpe_fill_rect(pm, hpe_rect(bb.x, bb.y + bb.h - bB, bb.w, bB),
   2052	                              bs->border_colors[2]);
   2053	            if (start && bL > 0.0f && bs->border_colors[3].a > 0)
   2054	                hpe_fill_rect(pm, hpe_rect(bb.x, bb.y, bL, bb.h), bs->border_colors[3]);
   2055	            if (end && bR > 0.0f && bs->border_colors[1].a > 0)
   2056	                hpe_fill_rect(pm, hpe_rect(bb.x + bb.w - bR, bb.y, bR, bb.h),
   2057	                              bs->border_colors[1]);
   2058	        }
  ```

- **L2158–2163** · `while` · 6 行 · 嵌套0 · 函数 `stacked_insert_sorted`

  ```c
   2158	    while (j >= 0 && (batch[j] > keyb ||
   2159	                      (batch[j] == keyb && stacked[j]->style.z_index > key->style.z_index))) {
   2160	        stacked[j + 1] = stacked[j];
   2161	        batch[j + 1] = batch[j];
   2162	        j--;
   2163	    }
  ```

- **L2187–2201** · `for` · 15 行 · 嵌套0 · 函数 `paint_box_children`

  ```c
   2187	    for (child = box->first_child; child; child = child->next) {
   2188	        int lv = stack_batch(child);
   2189	        if (lv == 1) {
   2190	            paint_box(ctx, pm, child, scroll);
   2191	            continue;
   2192	        }
   2193	        /* two independent growables: hpe_grow is a no-op once *cap >= need, so
   2194	         * sharing one cap counter would leave the second array NULL */
   2195	        stacked = (HpeBox **)hpe_grow(stacked, &scap_b, sc + 1, sizeof(HpeBox *));
   2196	        batch = (int *)hpe_grow(batch, &scap_i, sc + 1, sizeof(int));
   2197	        stacked[sc] = child;
   2198	        batch[sc] = lv;
   2199	        sc++;
   2200	        stacked_insert_sorted(stacked, batch, (int)sc);
   2201	    }
  ```

- **L2202–2203** · `for` · 2 行 · 嵌套0 · 函数 `paint_box_children`

  ```c
   2202	    for (r = 0; r < (int)sc; r++)
   2203	        paint_box(ctx, pm, stacked[r], scroll);
  ```

#### `src/paint/hpe_paint_details.c`（1 个）

- **L51–68** · `for` · 18 行 · 嵌套0 · 函数 `fill_triangle`

  ```c
     51	    for (row = 0; row < n; row++) {
     52	        float t = (float)row / (float)(n - 1); /* 0..1 down the bounding box */
     53	        float span = 0, rx = 0, rw = 0, ry = 0;
     54	        if (open) {
     55	            /* downward triangle: width grows from 0 to full */
     56	            span = MARKER_W * t;
     57	            rx = x + (MARKER_W - span) * 0.5f;
     58	            rw = span;
     59	            ry = y + (float)row;
     60	        } else {
     61	            /* rightward triangle: height shrinks toward the tip */
     62	            span = MARKER_W * (1.0f - t);
     63	            rx = x;
     64	            rw = 1.0f + span;
     65	            ry = y + (float)row;
     66	        }
     67	        hpe_fill_rect(pm, hpe_rect(rx, ry, rw, 1.0f), color);
     68	    }
  ```

#### `src/paint/hpe_paint_form.c`（8 个）

- **L56–60** · `for` · 5 行 · 嵌套0 · 函数 `selected_option_of`

  ```c
     56	    for (c = sel->first_child; c; c = c->next_sibling) {
     57	        if (c->type == HPE_NODE_ELEMENT && c->tag && !strcmp(c->tag, "option") &&
     58	            hpe_dom_attr(c, "selected"))
     59	            return c;
     60	    }
  ```

- **L86–91** · `for` · 6 行 · 嵌套0 · 函数 `ctl_text`

  ```c
     86	        for (c = opt->first_child; c; c = c->next_sibling) {
     87	            if (c->type == HPE_NODE_TEXT && c->text) {
     88	                snprintf(out + len, (size_t)(cap - len > 0 ? cap - len : 0), "%s", c->text);
     89	                len = (int)strlen(out);
     90	            }
     91	        }
  ```

- **L104–111** · `while` · 8 行 · 嵌套0 · 函数 `cps_len`

  ```c
    104	    while (*s) {
    105	        uint32_t cp = 0;
    106	        int k = hpe_utf8_next(s, &cp);
    107	        if (k <= 0)
    108	            break;
    109	        s += k;
    110	        n++;
    111	    }
  ```

- **L169–174** · `for` · 6 行 · 嵌套0 · 函数 `paint_field`

  ```c
    169	        for (i = 0; i < n; i++) {
    170	            hpe_fill_rect(pm, hpe_rect(x, cy - 2.0f, 4.0f, 4.0f), hpe_rgb(40, 40, 40));
    171	            x += 7.0f;
    172	            if (x > bb.x + bb.w - 6.0f)
    173	                break;
    174	        }
  ```

- **L199–206** · `for` · 8 行 · 嵌套0 · 函数 `paint_checkbox`

  ```c
    199	    for (t = 0.0f; t <= 1.0f; t += 0.02f) {
    200	        float ax = x0 + (mid_x - x0) * t;
    201	        float ay = y0 + (mid_y - y0) * t;
    202	        float bx = mid_x + (x1 - mid_x) * t;
    203	        float by = mid_y + (y1 - mid_y) * t;
    204	        hpe_fill_rect(pm, hpe_rect(ax, ay, 2.0f, 2.0f), FORM_TICK);
    205	        hpe_fill_rect(pm, hpe_rect(bx, by, 2.0f, 2.0f), FORM_TICK);
    206	    }
  ```

- **L219–226** · `for` · 8 行 · 嵌套0 · 函数 `paint_radio_dot`

  ```c
    219	    for (y = 0; y < (int)bb.h; y++) {
    220	        for (x = 0; x < (int)bb.w; x++) {
    221	            float dx = (float)x + 0.5f - bb.w * 0.5f;
    222	            float dy = (float)y + 0.5f - bb.h * 0.5f;
    223	            if (dx * dx + dy * dy <= r * r)
    224	                hpe_fill_rect(pm, hpe_rect(cx + dx, cy + dy, 1.0f, 1.0f), FORM_TICK);
    225	        }
    226	    }
  ```

- **L220–225** · `for` · 6 行 · 嵌套1 · 函数 `paint_radio_dot`

  ```c
    220	        for (x = 0; x < (int)bb.w; x++) {
    221	            float dx = (float)x + 0.5f - bb.w * 0.5f;
    222	            float dy = (float)y + 0.5f - bb.h * 0.5f;
    223	            if (dx * dx + dy * dy <= r * r)
    224	                hpe_fill_rect(pm, hpe_rect(cx + dx, cy + dy, 1.0f, 1.0f), FORM_TICK);
    225	        }
  ```

- **L296–299** · `for` · 4 行 · 嵌套0 · 函数 `paint_select_arrow`

  ```c
    296	    for (i = 0; i < 5; i++)
    297	        hpe_fill_rect(pm, hpe_rect(cx - 5.0f + (float)i, cy - 1.0f + (float)i,
    298	                                   10.0f - 2.0f * (float)i, 1.0f),
    299	                      FORM_THUMB);
  ```

#### `src/paint/hpe_svg.c`（76 个）

- **L295–310** · `for` · 16 行 · 嵌套0 · 函数 `stroke_capsule`

  ```c
    295	    for (py = by0; py < by1; py++) {
    296	        for (px = bx0; px < bx1; px++) {
    297	            float wx = (float)px + 0.5f - x0;
    298	            float wy = (float)py + 0.5f - y0;
    299	            float t = len2 > 0.0f ? (wx * vx + wy * vy) / len2 : 0.0f;
    300	            float dx = 0, dy = 0, d = 0;
    301	            if (t < 0.0f)
    302	                t = 0.0f;
    303	            if (t > 1.0f)
    304	                t = 1.0f;
    305	            dx = wx - t * vx;
    306	            dy = wy - t * vy;
    307	            d = sqrtf(dx * dx + dy * dy);
    308	            blend_px(pm, px, py, grad_color_at(grad, ctm, c, (float)px, (float)py), hw + 0.5f - d);
    309	        }
    310	    }
  ```

- **L296–309** · `for` · 14 行 · 嵌套1 · 函数 `stroke_capsule`

  ```c
    296	        for (px = bx0; px < bx1; px++) {
    297	            float wx = (float)px + 0.5f - x0;
    298	            float wy = (float)py + 0.5f - y0;
    299	            float t = len2 > 0.0f ? (wx * vx + wy * vy) / len2 : 0.0f;
    300	            float dx = 0, dy = 0, d = 0;
    301	            if (t < 0.0f)
    302	                t = 0.0f;
    303	            if (t > 1.0f)
    304	                t = 1.0f;
    305	            dx = wx - t * vx;
    306	            dy = wy - t * vy;
    307	            d = sqrtf(dx * dx + dy * dy);
    308	            blend_px(pm, px, py, grad_color_at(grad, ctm, c, (float)px, (float)py), hw + 0.5f - d);
    309	        }
  ```

- **L377–378** · `for` · 2 行 · 嵌套0 · 函数 `polys_free`

  ```c
    377	    for (i = 0; i < p->count; i++)
    378	        hpe_free(p->subs[i].pts);
  ```

- **L402–408** · `for` · 7 行 · 嵌套0 · 函数 `add_span`

  ```c
    402	    for (i = ia; i < ib; i++) {
    403	        float l = (float)i, r = (float)i + 1.0f;
    404	        float s = fmaxf(a, l), e = fminf(b, r);
    405	        int idx = i - x0;
    406	        if (e > s && idx >= 0 && idx < x1)
    407	            cov[idx] += (e - s) * w;
    408	    }
  ```

- **L431–445** · `for` · 15 行 · 嵌套0 · 函数 `polys_bbox_clipped`

  ```c
    431	    for (i = 0; i < p->count; i++) {
    432	        SubPath *sp = &p->subs[i];
    433	        int k = 0;
    434	        for (k = 0; k < sp->count; k++) {
    435	            float x = sp->pts[k * 2], y = sp->pts[k * 2 + 1];
    436	            if (x < minx)
    437	                minx = x;
    438	            if (x > maxx)
    439	                maxx = x;
    440	            if (y < miny)
    441	                miny = y;
    442	            if (y > maxy)
    443	                maxy = y;
    444	        }
    445	    }
  ```

- **L434–444** · `for` · 11 行 · 嵌套1 · 函数 `polys_bbox_clipped`

  ```c
    434	        for (k = 0; k < sp->count; k++) {
    435	            float x = sp->pts[k * 2], y = sp->pts[k * 2 + 1];
    436	            if (x < minx)
    437	                minx = x;
    438	            if (x > maxx)
    439	                maxx = x;
    440	            if (y < miny)
    441	                miny = y;
    442	            if (y > maxy)
    443	                maxy = y;
    444	        }
  ```

- **L481–497** · `for` · 17 行 · 嵌套0 · 函数 `polys_scanline`

  ```c
    481	    for (i = 0; i < p->count; i++) {
    482	        SubPath *sp = &p->subs[i];
    483	        int k = 0, n = sp->count;
    484	        for (k = 0; k < n; k++) {
    485	            int k2 = (k + 1) % n;
    486	            float ax = sp->pts[k * 2], ay = sp->pts[k * 2 + 1];
    487	            float bxp = sp->pts[k2 * 2], byp = sp->pts[k2 * 2 + 1];
    488	            float ymin = fminf(ay, byp), ymax = fmaxf(ay, byp);
    489	            if (sy < ymin || sy >= ymax)
    490	                continue;
    491	            if (nx + 1 > ncap) {
    492	                ncap = ncap ? ncap * 2 : 16;
    493	                xs = (float *)hpe_realloc(xs, (size_t)ncap * sizeof(float));
    494	            }
    495	            xs[nx++] = ax + (sy - ay) / (byp - ay) * (bxp - ax);
    496	        }
    497	    }
  ```

- **L484–496** · `for` · 13 行 · 嵌套1 · 函数 `polys_scanline`

  ```c
    484	        for (k = 0; k < n; k++) {
    485	            int k2 = (k + 1) % n;
    486	            float ax = sp->pts[k * 2], ay = sp->pts[k * 2 + 1];
    487	            float bxp = sp->pts[k2 * 2], byp = sp->pts[k2 * 2 + 1];
    488	            float ymin = fminf(ay, byp), ymax = fmaxf(ay, byp);
    489	            if (sy < ymin || sy >= ymax)
    490	                continue;
    491	            if (nx + 1 > ncap) {
    492	                ncap = ncap ? ncap * 2 : 16;
    493	                xs = (float *)hpe_realloc(xs, (size_t)ncap * sizeof(float));
    494	            }
    495	            xs[nx++] = ax + (sy - ay) / (byp - ay) * (bxp - ax);
    496	        }
  ```

- **L512–520** · `for` · 9 行 · 嵌套0 · 函数 `sort_floats`

  ```c
    512	    for (i = 1; i < nx; i++) {
    513	        float key = xs[i];
    514	        int j = i - 1;
    515	        while (j >= 0 && xs[j] > key) {
    516	            xs[j + 1] = xs[j];
    517	            j--;
    518	        }
    519	        xs[j + 1] = key;
    520	    }
  ```

- **L515–518** · `while` · 4 行 · 嵌套1 · 函数 `sort_floats`

  ```c
    515	        while (j >= 0 && xs[j] > key) {
    516	            xs[j + 1] = xs[j];
    517	            j--;
    518	        }
  ```

- **L640–664** · `for` · 25 行 · 嵌套0 · 函数 `fill_polys`

  ```c
    640	    for (py = y0; py < y1; py++) {
    641	        int px = 0;
    642	        float *xs = NULL;
    643	        int nx = 0, ncap = 0;
    644	        memset(cov, 0, (size_t)(x1 - x0) * sizeof(float));
    645	        for (s = 0; s < 4; s++) {
    646	            float sy = (float)py + ((float)s + 0.5f) * 0.25f;
    647	            polys_scanline(p, sy, &xs, &nx, &ncap);
    648	            sort_floats(xs, nx);
    649	            for (i = 0; i + 1 < nx; i += 2)
    650	                add_span(cov, x0, x1 - x0, xs[i], xs[i + 1], 0.25f);
    651	        }
    652	        hpe_free(xs);
    653	        for (px = 0; px < x1 - x0; px++) {
    654	            float cvg = cov[px];
    655	            HpeColor c = {0};
    656	            if (cvg <= 0.002f)
    657	                continue;
    658	            if (cvg > 1.0f)
    659	                cvg = 1.0f;
    660	            c = fill_grad_color(grad, color, (float)(x0 + px) + 0.5f, (float)py + 0.5f, lin, len2,
    661	                                rcx, rcy, rr);
    662	            blend_px(pm, x0 + px, py, c, cvg);
    663	        }
    664	    }
  ```

- **L645–651** · `for` · 7 行 · 嵌套1 · 函数 `fill_polys`

  ```c
    645	        for (s = 0; s < 4; s++) {
    646	            float sy = (float)py + ((float)s + 0.5f) * 0.25f;
    647	            polys_scanline(p, sy, &xs, &nx, &ncap);
    648	            sort_floats(xs, nx);
    649	            for (i = 0; i + 1 < nx; i += 2)
    650	                add_span(cov, x0, x1 - x0, xs[i], xs[i + 1], 0.25f);
    651	        }
  ```

- **L649–650** · `for` · 2 行 · 嵌套2 · 函数 `fill_polys` ⚠ 嵌套2层

  ```c
    649	            for (i = 0; i + 1 < nx; i += 2)
    650	                add_span(cov, x0, x1 - x0, xs[i], xs[i + 1], 0.25f);
  ```

- **L653–663** · `for` · 11 行 · 嵌套1 · 函数 `fill_polys`

  ```c
    653	        for (px = 0; px < x1 - x0; px++) {
    654	            float cvg = cov[px];
    655	            HpeColor c = {0};
    656	            if (cvg <= 0.002f)
    657	                continue;
    658	            if (cvg > 1.0f)
    659	                cvg = 1.0f;
    660	            c = fill_grad_color(grad, color, (float)(x0 + px) + 0.5f, (float)py + 0.5f, lin, len2,
    661	                                rcx, rcy, rr);
    662	            blend_px(pm, x0 + px, py, c, cvg);
    663	        }
  ```

- **L683–692** · `for` · 10 行 · 嵌套0 · 函数 `stroke_polys`

  ```c
    683	    for (i = 0; i < p->count; i++) {
    684	        SubPath *sp = &p->subs[i];
    685	        int n = sp->count;
    686	        for (k = 0; k + 1 < n; k++)
    687	            stroke_capsule(ctx->pm, sp->pts[k * 2], sp->pts[k * 2 + 1], sp->pts[(k + 1) * 2],
    688	                           sp->pts[(k + 1) * 2 + 1], width, color, grad, ctx->ctm);
    689	        if (n >= 2 && sp->closed) /* close the loop for visual continuity */
    690	            stroke_capsule(ctx->pm, sp->pts[(n - 1) * 2], sp->pts[(n - 1) * 2 + 1], sp->pts[0],
    691	                           sp->pts[1], width, color, grad, ctx->ctm);
    692	    }
  ```

- **L686–688** · `for` · 3 行 · 嵌套1 · 函数 `stroke_polys`

  ```c
    686	        for (k = 0; k + 1 < n; k++)
    687	            stroke_capsule(ctx->pm, sp->pts[k * 2], sp->pts[k * 2 + 1], sp->pts[(k + 1) * 2],
    688	                           sp->pts[(k + 1) * 2 + 1], width, color, grad, ctx->ctm);
  ```

- **L879–881** · `while` · 3 行 · 嵌套0 · 函数 `transform_read_name`

  ```c
    879	    while (*p && (hpe_ascii_lower((unsigned char)*p) >= 'a' &&
    880	                  hpe_ascii_lower((unsigned char)*p) <= 'z') && n + 1 < cap)
    881	        name[n++] = *p++;
  ```

- **L901–913** · `while` · 13 行 · 嵌套0 · 函数 `transform_read_args`

  ```c
    901	    while (*p && *p != ')' && vn < cap) {
    902	        char *end = NULL;
    903	        double d = 0;
    904	        while (*p == ' ' || *p == ',' || *p == '\t' || *p == '\n' || *p == '\r')
    905	            p++;
    906	        if (*p == ')')
    907	            break;
    908	        d = strtod(p, &end);
    909	        if (end == p)
    910	            break;
    911	        v[vn++] = (float)d;
    912	        p = end;
    913	    }
  ```

- **L904–905** · `while` · 2 行 · 嵌套1 · 函数 `transform_read_args`

  ```c
    904	        while (*p == ' ' || *p == ',' || *p == '\t' || *p == '\n' || *p == '\r')
    905	            p++;
  ```

- **L914–915** · `while` · 2 行 · 嵌套0 · 函数 `transform_read_args`

  ```c
    914	    while (*p && *p != ')')
    915	        p++;
  ```

- **L931–932** · `while` · 2 行 · 嵌套0 · 函数 `transform_skip_parens`

  ```c
    931	    while (*p && *p != ')')
    932	        p++;
  ```

- **L954–973** · `while` · 20 行 · 嵌套0 · 函数 `parse_transform`

  ```c
    954	    while (*p) {
    955	        char name[16] = {0};
    956	        float v[6] = {0};
    957	        int vn = 0;
    958	        while (*p == ' ' || *p == '\t' || *p == ',' || *p == '\n' || *p == '\r')
    959	            p++;
    960	        if (!*p)
    961	            break;
    962	        transform_read_name(&p, name, sizeof(name));
    963	        while (*p == ' ' || *p == '\t')
    964	            p++;
    965	        if (*p != '(') {
    966	            /* malformed: bail out to avoid an infinite loop */
    967	            p = transform_skip_parens(p);
    968	            continue;
    969	        }
    970	        p++;
    971	        vn = transform_read_args(&p, v, 6);
    972	        acc = mat_mul(acc, transform_from_name(name, v, vn));
    973	    }
  ```

- **L958–959** · `while` · 2 行 · 嵌套1 · 函数 `parse_transform`

  ```c
    958	        while (*p == ' ' || *p == '\t' || *p == ',' || *p == '\n' || *p == '\r')
    959	            p++;
  ```

- **L963–964** · `while` · 2 行 · 嵌套1 · 函数 `parse_transform`

  ```c
    963	        while (*p == ' ' || *p == '\t')
    964	            p++;
  ```

- **L995–999** · `for` · 5 行 · 嵌套0 · 函数 `find_by_id`

  ```c
    995	    for (c = root->first_child; c; c = c->next_sibling) {
    996	        HpeDomNode *r = find_by_id(c, id);
    997	        if (r)
    998	            return r;
    999	    }
  ```

- **L1111–1117** · `for` · 7 行 · 嵌套0 · 函数 `parse_gradient`

  ```c
   1111	    for (c = n->first_child; c; c = c->next_sibling) {
   1112	        if (c->type != HPE_NODE_ELEMENT || strcmp(c->tag, "stop"))
   1113	            continue;
   1114	        if (g->stop_count >= SVG_MAX_STOPS)
   1115	            break;
   1116	        parse_gradient_stop(c, g);
   1117	    }
  ```

- **L1217–1220** · `while` · 4 行 · 嵌套0 · 函数 `resolve_gradient`

  ```c
   1217	    while (hash[len] && hash[len] != ')' && len < sizeof(id) - 1) {
   1218	        id[len] = hash[len];
   1219	        len++;
   1220	    }
  ```

- **L1305–1310** · `for` · 6 行 · 嵌套0 · 函数 `flatten_cubic`

  ```c
   1305	    for (s = 1; s <= steps; s++) {
   1306	        float t = (float)s / (float)steps, mt = 1.0f - t;
   1307	        float bx = mt * mt * mt * x0 + 3 * mt * mt * t * x1 + 3 * mt * t * t * x2 + t * t * t * x3;
   1308	        float by = mt * mt * mt * y0 + 3 * mt * mt * t * y1 + 3 * mt * t * t * y2 + t * t * t * y3;
   1309	        dev_line(p, ctx, bx, by);
   1310	    }
  ```

- **L1336–1341** · `for` · 6 行 · 嵌套0 · 函数 `flatten_quad`

  ```c
   1336	    for (s = 1; s <= steps; s++) {
   1337	        float t = (float)s / (float)steps, mt = 1.0f - t;
   1338	        float bx = mt * mt * x0 + 2 * mt * t * x1 + t * t * x2;
   1339	        float by = mt * mt * y0 + 2 * mt * t * y1 + t * t * y2;
   1340	        dev_line(p, ctx, bx, by);
   1341	    }
  ```

- **L1444–1452** · `for` · 9 行 · 嵌套0 · 函数 `flatten_arc`

  ```c
   1444	    for (i = 1; i <= steps; i++) {
   1445	        float ex = 0, ey = 0, px = 0, py = 0;
   1446	        t = theta1 + dtheta * (float)i / (float)steps;
   1447	        ex = rx * cosf(t);
   1448	        ey = ry * sinf(t);
   1449	        px = trig[0] * ex - trig[1] * ey + cx;
   1450	        py = trig[1] * ex + trig[0] * ey + cy;
   1451	        dev_line(p, ctx, px, py);
   1452	    }
  ```

- **L1485–1487** · `for` · 3 行 · 嵌套0 · 函数 `path_cmd_argc`

  ```c
   1485	    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++)
   1486	        if (table[i].cmd == upper)
   1487	            return table[i].argc;
  ```

- **L1510–1511** · `while` · 2 行 · 嵌套0 · 函数 `path_skip_sep`

  ```c
   1510	    while (path_isspace(*pb->q))
   1511	        pb->q++;
  ```

- **L1526–1535** · `for` · 10 行 · 嵌套0 · 函数 `path_read_args`

  ```c
   1526	    for (i = 0; i < want; i++) {
   1527	        char *end = NULL;
   1528	        double v = 0;
   1529	        path_skip_sep(pb);
   1530	        v = strtod(pb->q, &end);
   1531	        if (end == pb->q)
   1532	            break;
   1533	        a[n++] = (float)v;
   1534	        pb->q = end;
   1535	    }
  ```

- **L1835–1846** · `while` · 12 行 · 嵌套0 · 函数 `build_path`

  ```c
   1835	    while (*pb.q) {
   1836	        path_skip_sep(&pb);
   1837	        if (!*pb.q)
   1838	            break;
   1839	        if ((*pb.q >= 'A' && *pb.q <= 'Z') || (*pb.q >= 'a' && *pb.q <= 'z')) {
   1840	            pb.cmd = *pb.q++;
   1841	            continue;
   1842	        }
   1843	        if (!pb.cmd)
   1844	            break;
   1845	        path_run_command(&pb);
   1846	    }
  ```

- **L1891–1903** · `while` · 13 行 · 嵌套0 · 函数 `text_read_rotate`

  ```c
   1891	    while (*v && dt->rot_count < 64) {
   1892	        char *end = NULL;
   1893	        double a = 0;
   1894	        while (*v == ' ' || *v == ',' || *v == '\t' || *v == '\n')
   1895	            v++;
   1896	        if (!*v)
   1897	            break;
   1898	        a = strtod(v, &end);
   1899	        if (end == v)
   1900	            break;
   1901	        dt->rot[dt->rot_count++] = (float)a;
   1902	        v = end;
   1903	    }
  ```

- **L1894–1895** · `while` · 2 行 · 嵌套1 · 函数 `text_read_rotate`

  ```c
   1894	        while (*v == ' ' || *v == ',' || *v == '\t' || *v == '\n')
   1895	            v++;
  ```

- **L2010–2017** · `for` · 8 行 · 嵌套0 · 函数 `mask_hstretch`

  ```c
   2010	    for (y = 0; y < src->height; y++) {
   2011	        for (x = 0; x < nw; x++) {
   2012	            int sx = (int)((float)x / ratio);
   2013	            if (sx >= src->width)
   2014	                sx = src->width - 1;
   2015	            out->coverage[y * nw + x] = src->coverage[y * src->width + sx];
   2016	        }
   2017	    }
  ```

- **L2011–2016** · `for` · 6 行 · 嵌套1 · 函数 `mask_hstretch`

  ```c
   2011	        for (x = 0; x < nw; x++) {
   2012	            int sx = (int)((float)x / ratio);
   2013	            if (sx >= src->width)
   2014	                sx = src->width - 1;
   2015	            out->coverage[y * nw + x] = src->coverage[y * src->width + sx];
   2016	        }
  ```

- **L2044–2055** · `for` · 12 行 · 嵌套0 · 函数 `mask_rotate`

  ```c
   2044	    for (i = 0; i < 4; i++) {
   2045	        float rx = vx[i] * cs - vy[i] * sn;
   2046	        float ry = vx[i] * sn + vy[i] * cs;
   2047	        if (i == 0 || rx < minx)
   2048	            minx = rx;
   2049	        if (i == 0 || rx > maxx)
   2050	            maxx = rx;
   2051	        if (i == 0 || ry < miny)
   2052	            miny = ry;
   2053	        if (i == 0 || ry > maxy)
   2054	            maxy = ry;
   2055	    }
  ```

- **L2060–2072** · `for` · 13 行 · 嵌套0 · 函数 `mask_rotate`

  ```c
   2060	    for (y = 0; y < out->height; y++) {
   2061	        for (x = 0; x < out->width; x++) {
   2062	            float dx = (float)x + 0.5f - (-minx);
   2063	            float dy = (float)y + 0.5f - (-miny);
   2064	            float sx = floorf(dx * cs + dy * sn);
   2065	            float sy = floorf(-dx * sn + dy * cs);
   2066	            int ix = (int)sx, iy = src->baseline + (int)sy;
   2067	            out->coverage[y * out->width + x] =
   2068	                (ix >= 0 && ix < src->width && iy >= 0 && iy < src->height)
   2069	                    ? src->coverage[iy * src->width + ix]
   2070	                    : 0;
   2071	        }
   2072	    }
  ```

- **L2061–2071** · `for` · 11 行 · 嵌套1 · 函数 `mask_rotate`

  ```c
   2061	        for (x = 0; x < out->width; x++) {
   2062	            float dx = (float)x + 0.5f - (-minx);
   2063	            float dy = (float)y + 0.5f - (-miny);
   2064	            float sx = floorf(dx * cs + dy * sn);
   2065	            float sy = floorf(-dx * sn + dy * cs);
   2066	            int ix = (int)sx, iy = src->baseline + (int)sy;
   2067	            out->coverage[y * out->width + x] =
   2068	                (ix >= 0 && ix < src->width && iy >= 0 && iy < src->height)
   2069	                    ? src->coverage[iy * src->width + ix]
   2070	                    : 0;
   2071	        }
  ```

- **L2099–2112** · `while` · 14 行 · 嵌套0 · 函数 `draw_text_stretched`

  ```c
   2099	    while ((int)(p - buf) < (int)len && *p) {
   2100	        uint32_t cp = 0;
   2101	        int adv = hpe_utf8_next(p, &cp);
   2102	        const HpeTextMask *mask = NULL;
   2103	        float cw = 0;
   2104	        if (adv <= 0)
   2105	            break;
   2106	        mask = hpe_font_mask(font, p, adv);
   2107	        if (mask)
   2108	            hpe_draw_text_mask(ctx->pm, (int)floorf(pen), (int)floorf(dev_y), mask, color);
   2109	        cw = hpe_font_advance(font, cp) * ratio;
   2110	        pen += cw;
   2111	        p += adv;
   2112	    }
  ```

- **L2155–2171** · `while` · 17 行 · 嵌套0 · 函数 `draw_text_glyphs_rot`

  ```c
   2155	    while ((int)(p - buf) < len && *p) {
   2156	        uint32_t cp = 0;
   2157	        int adv = hpe_utf8_next(p, &cp);
   2158	        const HpeTextMask *mask = NULL;
   2159	        float ang = 0;
   2160	        if (adv <= 0)
   2161	            break;
   2162	        mask = hpe_font_mask(font, p, adv);
   2163	        ang = gi < dt->rot_count ? dt->rot[gi] : 0.0f;
   2164	        if (mask && ang != 0.0f)
   2165	            mask = mask_rotate(mask, ang);
   2166	        if (mask)
   2167	            hpe_draw_text_mask(ctx->pm, (int)floorf(pen), (int)floorf(dev_y), mask, dt->color);
   2168	        pen += hpe_font_advance(font, cp) * adv_ratio;
   2169	        p += adv;
   2170	        gi++;
   2171	    }
  ```

- **L2266–2293** · `for` · 28 行 · 嵌套0 · 函数 `draw_text`

  ```c
   2266	    for (c = n->first_child; c; c = c->next_sibling) {
   2267	        if (c->type == HPE_NODE_TEXT && c->text) {
   2268	            seg_append(seg, sizeof(seg), &seg_len, c->text);
   2269	        } else if (c->type == HPE_NODE_ELEMENT && !strcmp(c->tag, "tspan")) {
   2270	            float v = 0;
   2271	            if (seg_len) {
   2272	                pen_x += draw_text_run(ctx, &dt, seg, seg_len, pen_x, pen_y);
   2273	                seg_len = 0;
   2274	            }
   2275	            if (attr_num(c, "x", &v))
   2276	                pen_x = v;
   2277	            if (attr_num(c, "y", &v))
   2278	                pen_y = v;
   2279	            if (attr_num(c, "dx", &v))
   2280	                pen_x += v;
   2281	            if (attr_num(c, "dy", &v))
   2282	                pen_y += v;
   2283	            if (attr_num(c, "textLength", &v))
   2284	                dt.text_len = v;
   2285	            text_read_rotate(c, &dt);
   2286	            {
   2287	                HpeDomNode *t;
   2288	                for (t = c->first_child; t; t = t->next_sibling)
   2289	                    if (t->type == HPE_NODE_TEXT && t->text)
   2290	                        seg_append(seg, sizeof(seg), &seg_len, t->text);
   2291	            }
   2292	        }
   2293	    }
  ```

- **L2288–2290** · `for` · 3 行 · 嵌套1 · 函数 `draw_text`

  ```c
   2288	                for (t = c->first_child; t; t = t->next_sibling)
   2289	                    if (t->type == HPE_NODE_TEXT && t->text)
   2290	                        seg_append(seg, sizeof(seg), &seg_len, t->text);
  ```

- **L2317–2324** · `for` · 8 行 · 嵌套0 · 函数 `ellipse_path`

  ```c
   2317	    for (k = 1; k <= n; k++) {
   2318	        float ang = (float)k / n * 6.2831853f;
   2319	        float ux = cx + cosf(ang) * rx;
   2320	        float uy = cy + sinf(ang) * ry;
   2321	        float dx = 0, dy = 0;
   2322	        mat_apply(ctx->ctm, ux, uy, &dx, &dy);
   2323	        sub_push(sp, dx, dy);
   2324	    }
  ```

- **L2364–2373** · `for` · 10 行 · 嵌套0 · 函数 `round_rect_path`

  ```c
   2364	        for (c = 0; c < 4; c++) {
   2365	            int k = 0, steps = 8;
   2366	            for (k = 1; k <= steps; k++) {
   2367	                float ang = corners[c].a0 + (corners[c].a1 - corners[c].a0) * (float)k / steps;
   2368	                float ux = corners[c].cx + cosf(ang) * r;
   2369	                float uy = corners[c].cy + sinf(ang) * r;
   2370	                mat_apply(ctx->ctm, ux, uy, &dx, &dy);
   2371	                sub_push(sp, dx, dy);
   2372	            }
   2373	        }
  ```

- **L2366–2372** · `for` · 7 行 · 嵌套1 · 函数 `round_rect_path`

  ```c
   2366	            for (k = 1; k <= steps; k++) {
   2367	                float ang = corners[c].a0 + (corners[c].a1 - corners[c].a0) * (float)k / steps;
   2368	                float ux = corners[c].cx + cosf(ang) * r;
   2369	                float uy = corners[c].cy + sinf(ang) * r;
   2370	                mat_apply(ctx->ctm, ux, uy, &dx, &dy);
   2371	                sub_push(sp, dx, dy);
   2372	            }
  ```

- **L2394–2419** · `while` · 26 行 · 嵌套0 · 函数 `points_path`

  ```c
   2394	    while (*q) {
   2395	        char *end = NULL;
   2396	        double vx = 0, vy = 0;
   2397	        while (*q == ' ' || *q == ',' || *q == '\t' || *q == '\n' || *q == '\r')
   2398	            q++;
   2399	        if (!*q)
   2400	            break;
   2401	        vx = strtod(q, &end);
   2402	        if (end == q)
   2403	            break;
   2404	        q = end;
   2405	        while (*q == ' ' || *q == ',' || *q == '\t' || *q == '\n' || *q == '\r')
   2406	            q++;
   2407	        vy = strtod(q, &end);
   2408	        if (end == q)
   2409	            break;
   2410	        q = end;
   2411	        if (!sp) {
   2412	            dev_move(p, ctx, (float)vx, (float)vy);
   2413	            sp = &p->subs[p->count - 1];
   2414	        } else {
   2415	            float dx, dy;
   2416	            mat_apply(ctx->ctm, (float)vx, (float)vy, &dx, &dy);
   2417	            sub_push(sp, dx, dy);
   2418	        }
   2419	    }
  ```

- **L2397–2398** · `while` · 2 行 · 嵌套1 · 函数 `points_path`

  ```c
   2397	        while (*q == ' ' || *q == ',' || *q == '\t' || *q == '\n' || *q == '\r')
   2398	            q++;
  ```

- **L2405–2406** · `while` · 2 行 · 嵌套1 · 函数 `points_path`

  ```c
   2405	        while (*q == ' ' || *q == ',' || *q == '\t' || *q == '\n' || *q == '\r')
   2406	            q++;
  ```

- **L2441–2472** · `while` · 32 行 · 嵌套0 · 函数 `points_bbox` ⚠ 长体32行

  ```c
   2441	    while (*q) {
   2442	        char *end = NULL;
   2443	        double vx = 0, vy = 0;
   2444	        while (*q == ' ' || *q == ',' || *q == '\t' || *q == '\n' || *q == '\r')
   2445	            q++;
   2446	        if (!*q)
   2447	            break;
   2448	        vx = strtod(q, &end);
   2449	        if (end == q)
   2450	            break;
   2451	        q = end;
   2452	        while (*q == ' ' || *q == ',' || *q == '\t' || *q == '\n' || *q == '\r')
   2453	            q++;
   2454	        vy = strtod(q, &end);
   2455	        if (end == q)
   2456	            break;
   2457	        q = end;
   2458	        if (!have) {
   2459	            *x0 = *x1 = (float)vx;
   2460	            *y0 = *y1 = (float)vy;
   2461	            have = 1;
   2462	        } else {
   2463	            if ((float)vx < *x0)
   2464	                *x0 = (float)vx;
   2465	            if ((float)vx > *x1)
   2466	                *x1 = (float)vx;
   2467	            if ((float)vy < *y0)
   2468	                *y0 = (float)vy;
   2469	            if ((float)vy > *y1)
   2470	                *y1 = (float)vy;
   2471	        }
   2472	    }
  ```

- **L2444–2445** · `while` · 2 行 · 嵌套1 · 函数 `points_bbox`

  ```c
   2444	        while (*q == ' ' || *q == ',' || *q == '\t' || *q == '\n' || *q == '\r')
   2445	            q++;
  ```

- **L2452–2453** · `while` · 2 行 · 嵌套1 · 函数 `points_bbox`

  ```c
   2452	        while (*q == ' ' || *q == ',' || *q == '\t' || *q == '\n' || *q == '\r')
   2453	            q++;
  ```

- **L2499–2512** · `for` · 14 行 · 嵌套0 · 函数 `path_bbox`

  ```c
   2499	    for (i = 0; i < p.count; i++) {
   2500	        SubPath *sp = &p.subs[i];
   2501	        for (k = 0; k < sp->count; k++) {
   2502	            float x = sp->pts[k * 2], y = sp->pts[k * 2 + 1];
   2503	            if (x < *x0)
   2504	                *x0 = x;
   2505	            if (x > *x1)
   2506	                *x1 = x;
   2507	            if (y < *y0)
   2508	                *y0 = y;
   2509	            if (y > *y1)
   2510	                *y1 = y;
   2511	        }
   2512	    }
  ```

- **L2501–2511** · `for` · 11 行 · 嵌套1 · 函数 `path_bbox`

  ```c
   2501	        for (k = 0; k < sp->count; k++) {
   2502	            float x = sp->pts[k * 2], y = sp->pts[k * 2 + 1];
   2503	            if (x < *x0)
   2504	                *x0 = x;
   2505	            if (x > *x1)
   2506	                *x1 = x;
   2507	            if (y < *y0)
   2508	                *y0 = y;
   2509	            if (y > *y1)
   2510	                *y1 = y;
   2511	        }
  ```

- **L2530–2531** · `for` · 2 行 · 嵌套0 · 函数 `grad_scale_alpha`

  ```c
   2530	    for (i = 0; i < grad->stop_count; i++)
   2531	        grad->stops[i].color.a = (uint8_t)(grad->stops[i].color.a * op);
  ```

- **L2655–2659** · `for` · 5 行 · 嵌套0 · 函数 `draw_children`

  ```c
   2655	    for (n = parent->first_child; n; n = n->next_sibling) {
   2656	        if (n->type != HPE_NODE_ELEMENT)
   2657	            continue;
   2658	        draw_element(ctx, n, ctm);
   2659	    }
  ```

- **L2713–2716** · `while` · 4 行 · 嵌套0 · 函数 `svg_ref_target`

  ```c
   2713	    while (hash[len] && hash[len] != ')' && len < sizeof(id) - 1) {
   2714	        id[len] = hash[len];
   2715	        len++;
   2716	    }
  ```

- **L2797–2810** · `for` · 14 行 · 嵌套0 · 函数 `svg_render_factor`

  ```c
   2797	    for (i = 0; i < n; i++) {
   2798	        uint32_t s = cov.pixels[i];
   2799	        float al = (float)(s >> 24) / 255.0f;
   2800	        float f = 0;
   2801	        if (luminance) {
   2802	            float lum = 0.299f * (float)((s >> 16) & 0xFF) +
   2803	                        0.587f * (float)((s >> 8) & 0xFF) +
   2804	                        0.114f * (float)(s & 0xFF);
   2805	            f = lum / 255.0f * al;
   2806	        } else {
   2807	            f = al;
   2808	        }
   2809	        fact[i] = (uint8_t)((float)fact[i] * f + 0.5f);
   2810	    }
  ```

- **L2860–2874** · `for` · 15 行 · 嵌套0 · 函数 `box_blur_dir`

  ```c
   2860	    for (i = 0; i < outer; i++) {
   2861	        const float *src = p + i * lo;
   2862	        float *dst = tmp + i * lo;
   2863	        float sum = 0.0f;
   2864	        for (j = -r; j <= r; j++) {
   2865	            int idx = j < 0 ? 0 : (j >= len ? len - 1 : j);
   2866	            sum += src[idx * st];
   2867	        }
   2868	        for (j = 0; j < len; j++) {
   2869	            int add = j + r + 1 < len ? j + r + 1 : len - 1;
   2870	            int rem = j - r > 0 ? j - r : 0;
   2871	            dst[j * st] = sum / (float)(2 * r + 1);
   2872	            sum += src[add * st] - src[rem * st];
   2873	        }
   2874	    }
  ```

- **L2864–2867** · `for` · 4 行 · 嵌套1 · 函数 `box_blur_dir`

  ```c
   2864	        for (j = -r; j <= r; j++) {
   2865	            int idx = j < 0 ? 0 : (j >= len ? len - 1 : j);
   2866	            sum += src[idx * st];
   2867	        }
  ```

- **L2868–2873** · `for` · 6 行 · 嵌套1 · 函数 `box_blur_dir`

  ```c
   2868	        for (j = 0; j < len; j++) {
   2869	            int add = j + r + 1 < len ? j + r + 1 : len - 1;
   2870	            int rem = j - r > 0 ? j - r : 0;
   2871	            dst[j * st] = sum / (float)(2 * r + 1);
   2872	            sum += src[add * st] - src[rem * st];
   2873	        }
  ```

- **L2893–2898** · `for` · 6 行 · 嵌套0 · 函数 `box_blur_plane`

  ```c
   2893	    for (it = 0; it < 3; it++) {
   2894	        if (rx > 0)
   2895	            box_blur_dir(plane, tmp, w, h, rx, 1);
   2896	        if (ry > 0)
   2897	            box_blur_dir(plane, tmp, w, h, ry, 0);
   2898	    }
  ```

- **L2923–2937** · `for` · 15 行 · 嵌套0 · 函数 `svg_filter_params`

  ```c
   2923	    for (c = f->first_child; c; c = c->next_sibling) {
   2924	        const char *v = NULL;
   2925	        if (c->type != HPE_NODE_ELEMENT)
   2926	            continue;
   2927	        if (hpe_str_ieq(c->tag, "feGaussianBlur")) {
   2928	            v = attr(c, "stdDeviation");
   2929	            if (v && sscanf(v, "%f %f", &us, &vs) >= 1) {
   2930	                if (vs == 0.0f && !strchr(v, ' ') && !strchr(v, ','))
   2931	                    vs = us;
   2932	            }
   2933	        } else if (hpe_str_ieq(c->tag, "feOffset")) {
   2934	            attr_num(c, "dx", &dx);
   2935	            attr_num(c, "dy", &dy);
   2936	        }
   2937	    }
  ```

- **L2968–2977** · `for` · 10 行 · 嵌套0 · 函数 `svg_filter_blur`

  ```c
   2968	    for (i = 0; i < w * h; i++) {
   2969	        uint32_t s = pm->pixels[i];
   2970	        /* premultiply by the RAW alpha (0..255) so the write-back division
   2971	         * by the blurred alpha restores the straight colour exactly */
   2972	        float a = (float)(s >> 24);
   2973	        ch[i] = (float)((s >> 16) & 0xFF) * a;
   2974	        ch[n + i] = (float)((s >> 8) & 0xFF) * a;
   2975	        ch[2 * n + i] = (float)(s & 0xFF) * a;
   2976	        ch[3 * n + i] = a;
   2977	    }
  ```

- **L2982–2998** · `for` · 17 行 · 嵌套0 · 函数 `svg_filter_blur`

  ```c
   2982	    for (i = 0; i < w * h; i++) {
   2983	        float a = ch[3 * n + i];
   2984	        uint32_t ao = (uint32_t)(a + 0.5f);
   2985	        if (ao > 255u)
   2986	            ao = 255u;
   2987	        if (ao == 0u) {
   2988	            pm->pixels[i] = 0;
   2989	            continue;
   2990	        }
   2991	        {
   2992	            uint32_t r = (uint32_t)(ch[i] / a + 0.5f);
   2993	            uint32_t g = (uint32_t)(ch[n + i] / a + 0.5f);
   2994	            uint32_t b = (uint32_t)(ch[2 * n + i] / a + 0.5f);
   2995	            pm->pixels[i] = ao << 24 | (r > 255u ? 255u : r) << 16 |
   2996	                            (g > 255u ? 255u : g) << 8 | (b > 255u ? 255u : b);
   2997	        }
   2998	    }
  ```

- **L3019–3044** · `for` · 26 行 · 嵌套0 · 函数 `svg_group_composite`

  ```c
   3019	    for (y = 0; y < g->h; y++) {
   3020	        int ty = g->y0 + y + ody;
   3021	        if (ty < dst->clip_y0 || ty >= dst->clip_y1 || ty < 0 || ty >= dst->height)
   3022	            continue;
   3023	        for (x = 0; x < g->w; x++) {
   3024	            int tx = g->x0 + x + odx;
   3025	            uint32_t s = g->pm.pixels[y * g->w + x];
   3026	            float sa = (float)(s >> 24) / 255.0f;
   3027	            float f = fact ? (float)fact[y * g->w + x] / 255.0f : 1.0f;
   3028	            float m = sa * f;
   3029	            uint32_t d = 0, r = 0, gg = 0, b = 0;
   3030	            if (m <= 0.002f)
   3031	                continue;
   3032	            if (tx < dst->clip_x0 || tx >= dst->clip_x1 || tx < 0 || tx >= dst->width)
   3033	                continue;
   3034	            d = dst->pixels[ty * dst->width + tx];
   3035	            r = (uint32_t)((float)((s >> 16) & 0xFF) * m +
   3036	                           (float)((d >> 16) & 0xFF) * (1.0f - m) + 0.5f);
   3037	            gg = (uint32_t)((float)((s >> 8) & 0xFF) * m +
   3038	                            (float)((d >> 8) & 0xFF) * (1.0f - m) + 0.5f);
   3039	            b = (uint32_t)((float)(s & 0xFF) * m + (float)(d & 0xFF) * (1.0f - m) + 0.5f);
   3040	            dst->pixels[ty * dst->width + tx] =
   3041	                    0xFF000000u | (r > 255u ? 255u : r) << 16 |
   3042	                    (gg > 255u ? 255u : gg) << 8 | (b > 255u ? 255u : b);
   3043	        }
   3044	    }
  ```

- **L3023–3043** · `for` · 21 行 · 嵌套1 · 函数 `svg_group_composite`

  ```c
   3023	        for (x = 0; x < g->w; x++) {
   3024	            int tx = g->x0 + x + odx;
   3025	            uint32_t s = g->pm.pixels[y * g->w + x];
   3026	            float sa = (float)(s >> 24) / 255.0f;
   3027	            float f = fact ? (float)fact[y * g->w + x] / 255.0f : 1.0f;
   3028	            float m = sa * f;
   3029	            uint32_t d = 0, r = 0, gg = 0, b = 0;
   3030	            if (m <= 0.002f)
   3031	                continue;
   3032	            if (tx < dst->clip_x0 || tx >= dst->clip_x1 || tx < 0 || tx >= dst->width)
   3033	                continue;
   3034	            d = dst->pixels[ty * dst->width + tx];
   3035	            r = (uint32_t)((float)((s >> 16) & 0xFF) * m +
   3036	                           (float)((d >> 16) & 0xFF) * (1.0f - m) + 0.5f);
   3037	            gg = (uint32_t)((float)((s >> 8) & 0xFF) * m +
   3038	                            (float)((d >> 8) & 0xFF) * (1.0f - m) + 0.5f);
   3039	            b = (uint32_t)((float)(s & 0xFF) * m + (float)(d & 0xFF) * (1.0f - m) + 0.5f);
   3040	            dst->pixels[ty * dst->width + tx] =
   3041	                    0xFF000000u | (r > 255u ? 255u : r) << 16 |
   3042	                    (gg > 255u ? 255u : gg) << 8 | (b > 255u ? 255u : b);
   3043	        }
  ```

- **L3189–3190** · `for` · 2 行 · 嵌套0 · 函数 `svg_draw_markers`

  ```c
   3189	    for (s = 0; s < p->count; s++)
   3190	        total += p->subs[s].count;
  ```

- **L3191–3209** · `for` · 19 行 · 嵌套0 · 函数 `svg_draw_markers`

  ```c
   3191	    for (s = 0; s < p->count && vidx < total; s++) {
   3192	        SubPath *sp = &p->subs[s];
   3193	        for (i = 0; i < sp->count; i++, vidx++) {
   3194	            float vx = sp->pts[i * 2], vy = sp->pts[i * 2 + 1];
   3195	            float ix = i > 0 ? vx - sp->pts[(i - 1) * 2] : 0.0f;
   3196	            float iy = i > 0 ? vy - sp->pts[(i - 1) * 2 + 1] : 0.0f;
   3197	            float ox = i + 1 < sp->count ? sp->pts[(i + 1) * 2] - vx : 0.0f;
   3198	            float oy = i + 1 < sp->count ? sp->pts[(i + 1) * 2 + 1] - vy : 0.0f;
   3199	            float ang = svg_marker_angle(ix, iy, ox, oy);
   3200	            HpeDomNode *m = vidx == 0 ? ms : (vidx == total - 1 ? me : mm);
   3201	            if (m) {
   3202	                sub->marker_depth++;
   3203	                svg_marker_at(sub, m, vx, vy, ang);
   3204	                sub->marker_depth--;
   3205	            }
   3206	            px = vx;
   3207	            py = vy;
   3208	        }
   3209	    }
  ```

- **L3193–3208** · `for` · 16 行 · 嵌套1 · 函数 `svg_draw_markers`

  ```c
   3193	        for (i = 0; i < sp->count; i++, vidx++) {
   3194	            float vx = sp->pts[i * 2], vy = sp->pts[i * 2 + 1];
   3195	            float ix = i > 0 ? vx - sp->pts[(i - 1) * 2] : 0.0f;
   3196	            float iy = i > 0 ? vy - sp->pts[(i - 1) * 2 + 1] : 0.0f;
   3197	            float ox = i + 1 < sp->count ? sp->pts[(i + 1) * 2] - vx : 0.0f;
   3198	            float oy = i + 1 < sp->count ? sp->pts[(i + 1) * 2 + 1] - vy : 0.0f;
   3199	            float ang = svg_marker_angle(ix, iy, ox, oy);
   3200	            HpeDomNode *m = vidx == 0 ? ms : (vidx == total - 1 ? me : mm);
   3201	            if (m) {
   3202	                sub->marker_depth++;
   3203	                svg_marker_at(sub, m, vx, vy, ang);
   3204	                sub->marker_depth--;
   3205	            }
   3206	            px = vx;
   3207	            py = vy;
   3208	        }
  ```

- **L3632–3647** · `for` · 16 行 · 嵌套0 · 函数 `point_in_polys`

  ```c
   3632	    for (i = 0; i < p->count; i++) {
   3633	        SubPath *sp = &p->subs[i];
   3634	        int n = sp->count;
   3635	        for (k = 0; k < n; k++) {
   3636	            int k2 = sp->closed ? (k + 1) % n : k + 1;
   3637	            float ax = 0, ay = 0, bx = 0, by = 0;
   3638	            if (k2 >= n)
   3639	                break;
   3640	            ax = sp->pts[k * 2];
   3641	            ay = sp->pts[k * 2 + 1];
   3642	            bx = sp->pts[k2 * 2];
   3643	            by = sp->pts[k2 * 2 + 1];
   3644	            if (((ay > y) != (by > y)) && (x < (bx - ax) * (y - ay) / (by - ay) + ax))
   3645	                inside = !inside;
   3646	        }
   3647	    }
  ```

- **L3635–3646** · `for` · 12 行 · 嵌套1 · 函数 `point_in_polys`

  ```c
   3635	        for (k = 0; k < n; k++) {
   3636	            int k2 = sp->closed ? (k + 1) % n : k + 1;
   3637	            float ax = 0, ay = 0, bx = 0, by = 0;
   3638	            if (k2 >= n)
   3639	                break;
   3640	            ax = sp->pts[k * 2];
   3641	            ay = sp->pts[k * 2 + 1];
   3642	            bx = sp->pts[k2 * 2];
   3643	            by = sp->pts[k2 * 2 + 1];
   3644	            if (((ay > y) != (by > y)) && (x < (bx - ax) * (y - ay) / (by - ay) + ax))
   3645	                inside = !inside;
   3646	        }
  ```

- **L3675–3678** · `while` · 4 行 · 嵌套0 · 函数 `use_ref_id`

  ```c
   3675	    while (hash[len] && len < cap - 1) {
   3676	        id[len] = hash[len];
   3677	        len++;
   3678	    }
  ```

- **L3698–3702** · `for` · 5 行 · 嵌套0 · 函数 `hit_children`

  ```c
   3698	    for (c = node->first_child; c; c = c->next_sibling) {
   3699	        HpeDomNode *r = hit_walk(ctx, c, dx, dy);
   3700	        if (r)
   3701	            best = r;
   3702	    }
  ```


### canvas 画布（28 个）

#### `src/canvas/hpe_canvas.c`（28 个）

- **L74–76** · `for` · 3 行 · 嵌套0 · 函数 `hpe_canvas_find`

  ```c
     74	    for (i = 0; i < g_count; i++)
     75	        if (g_entries[i].node == node)
     76	            return g_entries[i].surface;
  ```

- **L170–173** · `for` · 4 行 · 嵌套0 · 函数 `hpe_canvas_shutdown`

  ```c
    170	    for (i = 0; i < g_count; i++) {
    171	        hpe_pixmap_free(&g_entries[i].surface->pm);
    172	        hpe_free(g_entries[i].surface);
    173	    }
  ```

- **L346–368** · `for` · 23 行 · 嵌套0 · 函数 `canvas_fill_quad`

  ```c
    346	    for (y = ymin; y <= ymax; y++) {
    347	        float ty = (float)y + 0.5f;
    348	        float xs[2] = {0};
    349	        int nx = 0;
    350	        float ey[4] = {y0, y1, y2, y3};
    351	        int i = 0;
    352	        for (i = 0; i < 4; i++) {
    353	            int j = (i + 1) & 3;
    354	            float ax = i == 0 ? x0 : (i == 1 ? x1 : (i == 2 ? x2 : x3));
    355	            float bx = j == 0 ? x0 : (j == 1 ? x1 : (j == 2 ? x2 : x3));
    356	            if ((ey[i] <= ty && ey[j] > ty) || (ey[j] <= ty && ey[i] > ty)) {
    357	                if (nx < 2)
    358	                    xs[nx++] = ax + (bx - ax) * (ty - ey[i]) / (ey[j] - ey[i]);
    359	            }
    360	        }
    361	        if (nx >= 2) {
    362	            int xa = (int)ceilf(xs[0] < xs[1] ? xs[0] : xs[1]);
    363	            int xb = (int)ceilf(xs[0] < xs[1] ? xs[1] : xs[0]);
    364	            int x = 0;
    365	            for (x = xa; x < xb; x++)
    366	                canvas_put_pixel(c, x, y, col);
    367	        }
    368	    }
  ```

- **L352–360** · `for` · 9 行 · 嵌套1 · 函数 `canvas_fill_quad`

  ```c
    352	        for (i = 0; i < 4; i++) {
    353	            int j = (i + 1) & 3;
    354	            float ax = i == 0 ? x0 : (i == 1 ? x1 : (i == 2 ? x2 : x3));
    355	            float bx = j == 0 ? x0 : (j == 1 ? x1 : (j == 2 ? x2 : x3));
    356	            if ((ey[i] <= ty && ey[j] > ty) || (ey[j] <= ty && ey[i] > ty)) {
    357	                if (nx < 2)
    358	                    xs[nx++] = ax + (bx - ax) * (ty - ey[i]) / (ey[j] - ey[i]);
    359	            }
    360	        }
  ```

- **L365–366** · `for` · 2 行 · 嵌套1 · 函数 `canvas_fill_quad`

  ```c
    365	            for (x = xa; x < xb; x++)
    366	                canvas_put_pixel(c, x, y, col);
  ```

- **L421–438** · `for` · 18 行 · 嵌套0 · 函数 `canvas_erase_quad`

  ```c
    421	    for (y = ymin; y <= ymax; y++) {
    422	        float ty = (float)y + 0.5f, xs[2];
    423	        int nx = 0, i = 0;
    424	        for (i = 0; i < 4; i++) {
    425	            int j = (i + 1) & 3;
    426	            if ((ey[i] <= ty && ey[j] > ty) || (ey[j] <= ty && ey[i] > ty)) {
    427	                if (nx < 2)
    428	                    xs[nx++] = ex[i] + (ex[j] - ex[i]) * (ty - ey[i]) / (ey[j] - ey[i]);
    429	            }
    430	        }
    431	        if (nx < 2)
    432	            continue;
    433	        xa = (int)ceilf(xs[0] < xs[1] ? xs[0] : xs[1]);
    434	        xb = (int)ceilf(xs[0] < xs[1] ? xs[1] : xs[0]);
    435	        for (x = xa; x < xb; x++)
    436	            if (x >= 0 && y >= 0 && x < c->pm.width && y < c->pm.height)
    437	                c->pm.pixels[(size_t)y * (size_t)c->pm.width + (size_t)x] = 0;
    438	    }
  ```

- **L424–430** · `for` · 7 行 · 嵌套1 · 函数 `canvas_erase_quad`

  ```c
    424	        for (i = 0; i < 4; i++) {
    425	            int j = (i + 1) & 3;
    426	            if ((ey[i] <= ty && ey[j] > ty) || (ey[j] <= ty && ey[i] > ty)) {
    427	                if (nx < 2)
    428	                    xs[nx++] = ex[i] + (ex[j] - ex[i]) * (ty - ey[i]) / (ey[j] - ey[i]);
    429	            }
    430	        }
  ```

- **L435–437** · `for` · 3 行 · 嵌套1 · 函数 `canvas_erase_quad`

  ```c
    435	        for (x = xa; x < xb; x++)
    436	            if (x >= 0 && y >= 0 && x < c->pm.width && y < c->pm.height)
    437	                c->pm.pixels[(size_t)y * (size_t)c->pm.width + (size_t)x] = 0;
  ```

- **L494–499** · `for` · 6 行 · 嵌套0 · 函数 `canvas_brush_line`

  ```c
    494	    for (t = 0.0f; t <= 1.0f; t += step) {
    495	        float px = ax + dx * t, py = ay + dy * t;
    496	        for (iy = -r; iy <= r; iy++)
    497	            for (ix = -r; ix <= r; ix++)
    498	                canvas_put_pixel(c, (int)floorf(px) + ix, (int)floorf(py) + iy, col);
    499	    }
  ```

- **L496–497** · `for` · 2 行 · 嵌套1 · 函数 `canvas_brush_line`

  ```c
    496	        for (iy = -r; iy <= r; iy++)
    497	            for (ix = -r; ix <= r; ix++)
  ```

- **L497–498** · `for` · 2 行 · 嵌套1 · 函数 `canvas_brush_line`

  ```c
    497	            for (ix = -r; ix <= r; ix++)
    498	                canvas_put_pixel(c, (int)floorf(px) + ix, (int)floorf(py) + iy, col);
  ```

- **L624–624** · `while` · 1 行 · 嵌套0 · 函数 `hpe_canvas_arc`

  ```c
    624	        while (sweep <= 0.0f) sweep += 2.0f * (float)M_PI;
  ```

- **L626–626** · `while` · 1 行 · 嵌套0 · 函数 `hpe_canvas_arc`

  ```c
    626	        while (sweep >= 0.0f) sweep -= 2.0f * (float)M_PI;
  ```

- **L632–641** · `for` · 10 行 · 嵌套0 · 函数 `hpe_canvas_arc`

  ```c
    632	    for (i = 0; i <= n; i++) {
    633	        t = (float)i / (float)n;
    634	        ang = a0 + sweep * t;
    635	        px = x + r * cosf(ang);
    636	        py = y + r * sinf(ang);
    637	        if (i == 0 && c->path_count == 0)
    638	            hpe_canvas_move_to(c, px, py);
    639	        else
    640	            hpe_canvas_line_to(c, px, py);
    641	    }
  ```

- **L667–668** · `for` · 2 行 · 嵌套0 · 函数 `canvas_fill_subpath`

  ```c
    667	        for (i = start; i < end; i++)
    668	            canvas_tf(c, c->path[i].x, c->path[i].y, &tx[i], &ty[i]);
  ```

- **L671–674** · `for` · 4 行 · 嵌套0 · 函数 `canvas_fill_subpath`

  ```c
    671	        for (i = start + 1; i < end; i++) {
    672	            if (ty[i] < miny) miny = ty[i];
    673	            if (ty[i] > maxy) maxy = ty[i];
    674	        }
  ```

- **L677–702** · `for` · 26 行 · 嵌套0 · 函数 `canvas_fill_subpath`

  ```c
    677	        for (y = ymin; y <= ymax; y++) {
    678	            float tyv = (float)y + 0.5f, xs[HPE_CANVAS_PATH_MAX];
    679	            int nx = 0, j = 0;
    680	            for (j = start; j < end; j++) {
    681	                int k = j + 1 >= end ? start : j + 1;
    682	                if ((ty[j] <= tyv && ty[k] > tyv) || (ty[k] <= tyv && ty[j] > tyv)) {
    683	                    if (nx < HPE_CANVAS_PATH_MAX)
    684	                        xs[nx++] = tx[j] + (tx[k] - tx[j]) * (tyv - ty[j]) / (ty[k] - ty[j]);
    685	                }
    686	            }
    687	            /* sort crossings by x, then fill even-odd spans */
    688	            for (j = 1; j < nx; j++) {
    689	                float key = xs[j];
    690	                int m = j - 1;
    691	                while (m >= 0 && xs[m] > key) {
    692	                    xs[m + 1] = xs[m];
    693	                    m--;
    694	                }
    695	                xs[m + 1] = key;
    696	            }
    697	            for (j = 0; j + 1 < nx; j += 2) {
    698	                int xa = (int)ceilf(xs[j]), xb = (int)ceilf(xs[j + 1]), x;
    699	                for (x = xa; x < xb; x++)
    700	                    canvas_put_pixel(c, x, y, col);
    701	            }
    702	        }
  ```

- **L680–686** · `for` · 7 行 · 嵌套1 · 函数 `canvas_fill_subpath`

  ```c
    680	            for (j = start; j < end; j++) {
    681	                int k = j + 1 >= end ? start : j + 1;
    682	                if ((ty[j] <= tyv && ty[k] > tyv) || (ty[k] <= tyv && ty[j] > tyv)) {
    683	                    if (nx < HPE_CANVAS_PATH_MAX)
    684	                        xs[nx++] = tx[j] + (tx[k] - tx[j]) * (tyv - ty[j]) / (ty[k] - ty[j]);
    685	                }
    686	            }
  ```

- **L688–696** · `for` · 9 行 · 嵌套1 · 函数 `canvas_fill_subpath`

  ```c
    688	            for (j = 1; j < nx; j++) {
    689	                float key = xs[j];
    690	                int m = j - 1;
    691	                while (m >= 0 && xs[m] > key) {
    692	                    xs[m + 1] = xs[m];
    693	                    m--;
    694	                }
    695	                xs[m + 1] = key;
    696	            }
  ```

- **L691–694** · `while` · 4 行 · 嵌套2 · 函数 `canvas_fill_subpath` ⚠ 嵌套2层

  ```c
    691	                while (m >= 0 && xs[m] > key) {
    692	                    xs[m + 1] = xs[m];
    693	                    m--;
    694	                }
  ```

- **L697–701** · `for` · 5 行 · 嵌套1 · 函数 `canvas_fill_subpath`

  ```c
    697	            for (j = 0; j + 1 < nx; j += 2) {
    698	                int xa = (int)ceilf(xs[j]), xb = (int)ceilf(xs[j + 1]), x;
    699	                for (x = xa; x < xb; x++)
    700	                    canvas_put_pixel(c, x, y, col);
    701	            }
  ```

- **L699–700** · `for` · 2 行 · 嵌套2 · 函数 `canvas_fill_subpath` ⚠ 嵌套2层

  ```c
    699	                for (x = xa; x < xb; x++)
    700	                    canvas_put_pixel(c, x, y, col);
  ```

- **L721–726** · `for` · 6 行 · 嵌套0 · 函数 `hpe_canvas_fill_path`

  ```c
    721	    for (i = 1; i <= c->path_count; i++) {
    722	        if (i == c->path_count || c->path[i].move) {
    723	            canvas_fill_subpath(c, start, i, c->fill_style);
    724	            start = i;
    725	        }
    726	    }
  ```

- **L743–748** · `for` · 6 行 · 嵌套0 · 函数 `hpe_canvas_stroke_path`

  ```c
    743	    for (i = 1; i < c->path_count; i++) {
    744	        if (c->path[i].move)
    745	            continue;
    746	        canvas_brush_line(c, c->path[i - 1].x, c->path[i - 1].y,
    747	                          c->path[i].x, c->path[i].y, c->stroke_style);
    748	    }
  ```

- **L931–941** · `for` · 11 行 · 嵌套0 · 函数 `hpe_canvas_get_image_data`

  ```c
    931	    for (j = y; j < y + h; j++) {
    932	        for (i = x; i < x + w; i++) {
    933	            uint32_t p = 0;
    934	            if (i >= 0 && j >= 0 && i < c->pm.width && j < c->pm.height)
    935	                p = c->pm.pixels[(size_t)j * (size_t)c->pm.width + (size_t)i];
    936	            out[k++] = (uint8_t)((p >> 16) & 0xff);
    937	            out[k++] = (uint8_t)((p >> 8) & 0xff);
    938	            out[k++] = (uint8_t)(p & 0xff);
    939	            out[k++] = (uint8_t)((p >> 24) & 0xff);
    940	        }
    941	    }
  ```

- **L932–940** · `for` · 9 行 · 嵌套1 · 函数 `hpe_canvas_get_image_data`

  ```c
    932	        for (i = x; i < x + w; i++) {
    933	            uint32_t p = 0;
    934	            if (i >= 0 && j >= 0 && i < c->pm.width && j < c->pm.height)
    935	                p = c->pm.pixels[(size_t)j * (size_t)c->pm.width + (size_t)i];
    936	            out[k++] = (uint8_t)((p >> 16) & 0xff);
    937	            out[k++] = (uint8_t)((p >> 8) & 0xff);
    938	            out[k++] = (uint8_t)(p & 0xff);
    939	            out[k++] = (uint8_t)((p >> 24) & 0xff);
    940	        }
  ```

- **L963–971** · `for` · 9 行 · 嵌套0 · 函数 `hpe_canvas_put_image_data`

  ```c
    963	    for (j = y; j < y + h; j++) {
    964	        for (i = x; i < x + w; i++) {
    965	            uint32_t p = ((uint32_t)in[k + 3] << 24) | ((uint32_t)in[k] << 16) |
    966	                         ((uint32_t)in[k + 1] << 8) | (uint32_t)in[k + 2];
    967	            k += 4;
    968	            if (i >= 0 && j >= 0 && i < c->pm.width && j < c->pm.height)
    969	                c->pm.pixels[(size_t)j * (size_t)c->pm.width + (size_t)i] = p;
    970	        }
    971	    }
  ```

- **L964–970** · `for` · 7 行 · 嵌套1 · 函数 `hpe_canvas_put_image_data`

  ```c
    964	        for (i = x; i < x + w; i++) {
    965	            uint32_t p = ((uint32_t)in[k + 3] << 24) | ((uint32_t)in[k] << 16) |
    966	                         ((uint32_t)in[k + 1] << 8) | (uint32_t)in[k + 2];
    967	            k += 4;
    968	            if (i >= 0 && j >= 0 && i < c->pm.width && j < c->pm.height)
    969	                c->pm.pixels[(size_t)j * (size_t)c->pm.width + (size_t)i] = p;
    970	        }
  ```


### js 引擎（512 个）

#### `src/js/hpe_js_async.c`（1 个）

- **L246–247** · `for` · 2 行 · 嵌套0 · 函数 `hpe_js_async_create`

  ```c
    246	        for (i = 0; i < argc; i++)
    247	            a->args[i] = args[i];
  ```

#### `src/js/hpe_js_bigint.c`（26 个）

- **L88–89** · `while` · 2 行 · 嵌套0 · 函数 `bi_norm`

  ```c
     88	    while (a->n > 1 && a->limb[a->n - 1] == 0)
     89	        a->n--;
  ```

- **L145–147** · `for` · 3 行 · 嵌套0 · 函数 `bi_cmp_abs`

  ```c
    145	    for (i = a->n - 1; i >= 0; i--)
    146	        if (a->limb[i] != b->limb[i])
    147	            return a->limb[i] < b->limb[i] ? -1 : 1;
  ```

- **L165–173** · `for` · 9 行 · 嵌套0 · 函数 `bi_add_abs`

  ```c
    165	    for (i = 0; i < m; i++) {
    166	        uint64_t s = carry;
    167	        if (i < a->n)
    168	            s += a->limb[i];
    169	        if (i < b->n)
    170	            s += b->limb[i];
    171	        r->limb[i] = (uint32_t)(s & 0xFFFFFFFFu);
    172	        carry = s >> 32;
    173	    }
  ```

- **L196–205** · `for` · 10 行 · 嵌套0 · 函数 `bi_sub_abs_inplace`

  ```c
    196	    for (i = 0; i < a->n; i++) {
    197	        int64_t d = (int64_t)a->limb[i] - borrow - (i < b->n ? (int64_t)b->limb[i] : 0);
    198	        if (d < 0) {
    199	            d += 0x100000000LL;
    200	            borrow = 1;
    201	        } else {
    202	            borrow = 0;
    203	        }
    204	        a->limb[i] = (uint32_t)d;
    205	    }
  ```

- **L242–250** · `for` · 9 行 · 嵌套0 · 函数 `bi_mul_abs`

  ```c
    242	    for (i = 0; i < a->n; i++) {
    243	        uint64_t carry = 0;
    244	        for (j = 0; j < b->n; j++) {
    245	            uint64_t s = (uint64_t)a->limb[i] * b->limb[j] + r->limb[i + j] + carry;
    246	            r->limb[i + j] = (uint32_t)(s & 0xFFFFFFFFu);
    247	            carry = s >> 32;
    248	        }
    249	        r->limb[i + b->n] = (uint32_t)carry;
    250	    }
  ```

- **L244–248** · `for` · 5 行 · 嵌套1 · 函数 `bi_mul_abs`

  ```c
    244	        for (j = 0; j < b->n; j++) {
    245	            uint64_t s = (uint64_t)a->limb[i] * b->limb[j] + r->limb[i + j] + carry;
    246	            r->limb[i + j] = (uint32_t)(s & 0xFFFFFFFFu);
    247	            carry = s >> 32;
    248	        }
  ```

- **L298–302** · `for` · 5 行 · 嵌套0 · 函数 `bi_shl1`

  ```c
    298	    for (i = 0; i < a->n; i++) {
    299	        uint32_t v = (uint32_t)(a->limb[i] >> 31);
    300	        a->limb[i] = (uint32_t)((a->limb[i] << 1) | carry);
    301	        carry = v;
    302	    }
  ```

- **L324–328** · `for` · 5 行 · 嵌套0 · 函数 `bi_divmod_small_inplace`

  ```c
    324	    for (i = a->n - 1; i >= 0; i--) {
    325	        uint64_t cur = (rem << 32) | a->limb[i];
    326	        a->limb[i] = (uint32_t)(cur / d);
    327	        rem = cur % d;
    328	    }
  ```

- **L352–361** · `for` · 10 行 · 嵌套0 · 函数 `bi_divmod_abs`

  ```c
    352	    for (i = bits - 1; i >= 0; i--) {
    353	        bi_shl1(r);
    354	        if (bi_get_bit(a, i))
    355	            r->limb[0] |= 1u;
    356	        bi_apply_sign(r, 1);
    357	        if (bi_cmp_abs(r, b) >= 0) {
    358	            bi_sub_abs_inplace(r, b);
    359	            bi_set_bit(q, i);
    360	        }
    361	    }
  ```

- **L387–388** · `for` · 2 行 · 嵌套0 · 函数 `bi_to_twos`

  ```c
    387	        for (i = 0; i < a->n && i < nl; i++)
    388	            out[i] = a->limb[i];
  ```

- **L391–392** · `for` · 2 行 · 嵌套0 · 函数 `bi_to_twos`

  ```c
    391	    for (i = 0; i < nl; i++)
    392	        out[i] = i < a->n ? ~a->limb[i] : 0xFFFFFFFFu;
  ```

- **L393–397** · `for` · 5 行 · 嵌套0 · 函数 `bi_to_twos`

  ```c
    393	    for (i = 0; i < nl; i++) {
    394	        out[i] = out[i] + 1u;
    395	        if (out[i] != 0)
    396	            break;
    397	    }
  ```

- **L416–417** · `for` · 2 行 · 嵌套0 · 函数 `bi_mask_bits`

  ```c
    416	    for (i = top + 1; i < a->n; i++)
    417	        a->limb[i] = 0;
  ```

- **L484–485** · `while` · 2 行 · 嵌套0 · 函数 `bi_to_radix`

  ```c
    484	    while (!bi_is_zero(t))
    485	        buf[len++] = k_digits[bi_divmod_small_inplace(t, (uint32_t)radix)];
  ```

- **L488–492** · `for` · 5 行 · 嵌套0 · 函数 `bi_to_radix`

  ```c
    488	    for (i = 0; i < len / 2; i++) {
    489	        char c = buf[i];
    490	        buf[i] = buf[len - 1 - i];
    491	        buf[len - 1 - i] = c;
    492	    }
  ```

- **L514–527** · `for` · 14 行 · 嵌套0 · 函数 `bi_from_radix`

  ```c
    514	    for (; *s; s++) {
    515	        uint64_t carry = 0;
    516	        int d = bi_digit(*s), i;
    517	        if (d < 0 || d >= radix)
    518	            continue;
    519	        carry = (uint64_t)d;
    520	        for (i = 0; i < a->n; i++) {
    521	            uint64_t cur = (uint64_t)a->limb[i] * (uint32_t)radix + carry;
    522	            a->limb[i] = (uint32_t)(cur & 0xFFFFFFFFu);
    523	            carry = cur >> 32;
    524	        }
    525	        if (carry && a->n < a->cap)
    526	            a->limb[a->n++] = (uint32_t)carry;
    527	    }
  ```

- **L520–524** · `for` · 5 行 · 嵌套1 · 函数 `bi_from_radix`

  ```c
    520	        for (i = 0; i < a->n; i++) {
    521	            uint64_t cur = (uint64_t)a->limb[i] * (uint32_t)radix + carry;
    522	            a->limb[i] = (uint32_t)(cur & 0xFFFFFFFFu);
    523	            carry = cur >> 32;
    524	        }
  ```

- **L581–584** · `while` · 4 行 · 嵌套0 · 函数 `js_bigint_from_i64`

  ```c
    581	    while (u) {
    582	        a->limb[a->n++] = (uint32_t)(u & 0xFFFFFFFFu);
    583	        u >>= 32;
    584	    }
  ```

- **L668–669** · `for` · 2 行 · 嵌套0 · 函数 `js_bigint_to_number`

  ```c
    668	    for (i = a->n - 1; i >= 0; i--)
    669	        d = d * 4294967296.0 + (double)a->limb[i];
  ```

- **L821–823** · `for` · 3 行 · 嵌套0 · 函数 `bi_bitlen`

  ```c
    821	    for (i = a->n * 32; i > 0; i--)
    822	        if (bi_get_bit(a, i - 1))
    823	            return i;
  ```

- **L858–863** · `for` · 6 行 · 嵌套0 · 函数 `js_bigint_pow`

  ```c
    858	    for (i = 0; i < maxbit; i++) {
    859	        if (bi_get_bit(exp, i))
    860	            result = bi_mul_abs(js, result, b);
    861	        if (i + 1 < maxbit)
    862	            b = bi_mul_abs(js, b, b);
    863	    }
  ```

- **L886–887** · `for` · 2 行 · 嵌套0 · 函数 `bi_bitwise`

  ```c
    886	    for (i = 0; i < nl; i++)
    887	        lt[i] = op == JS_OP_BAND ? (lt[i] & rt[i]) : op == JS_OP_BOR ? (lt[i] | rt[i]) : (lt[i] ^ rt[i]);
  ```

- **L952–953** · `for` · 2 行 · 嵌套0 · 函数 `bi_shl_n`

  ```c
    952	        for (i = b->n; i > 0; i--)
    953	            b->limb[i] = (uint32_t)((b->limb[i] << bits) | (b->limb[i - 1] >> (32 - bits)));
  ```

- **L980–981** · `for` · 2 行 · 嵌套0 · 函数 `bi_shr_n`

  ```c
    980	    for (i = 0; i < b->n; i++)
    981	        b->limb[i] = a->limb[i + limbs];
  ```

- **L983–984** · `for` · 2 行 · 嵌套0 · 函数 `bi_shr_n`

  ```c
    983	        for (i = 0; i + 1 < b->n; i++)
    984	            b->limb[i] = (uint32_t)((b->limb[i] >> bits) | (b->limb[i + 1] << (32 - bits)));
  ```

- **L1023–1024** · `for` · 2 行 · 嵌套0 · 函数 `js_bigint_shift`

  ```c
   1023	        for (i = 0; i < (int)n && i < src->n * 32; i++)
   1024	            lost |= bi_get_bit(src, i);
  ```

#### `src/js/hpe_js_buffer.c`（17 个）

- **L225–236** · `for` · 12 行 · 嵌套0 · 函数 `ta_store_big`

  ```c
    225	        for (i = 0; i < 8; i++) {
    226	            int idx = len - 2 - 2 * i;
    227	            int hi = idx >= 0 ? ta_hexval(hex[idx]) : 0;
    228	            int lo = idx + 1 >= 0 ? ta_hexval(hex[idx + 1]) : 0;
    229	            unsigned int byte = (unsigned int)((hi << 4) | lo);
    230	            if (neg) {
    231	                unsigned int t = (~byte & 0xFFu) + borrow;
    232	                byte = t & 0xFFu;
    233	                borrow = t >> 8;
    234	            }
    235	            p[i] = (unsigned char)byte;
    236	        }
  ```

- **L273–274** · `for` · 2 行 · 嵌套0 · 函数 `ta_store`

  ```c
    273	    for (i = 0; i < t->bytes; i++)
    274	        p[i] = (unsigned char)((u >> (8 * i)) & 0xFF);
  ```

- **L291–292** · `for` · 2 行 · 嵌套0 · 函数 `ta_load_bigu`

  ```c
    291	    for (i = 0; i < 8; i++)
    292	        snprintf(hex + i * 2, 3, "%02x", p[7 - i]);
  ```

- **L321–322** · `for` · 2 行 · 嵌套0 · 函数 `ta_load`

  ```c
    321	    for (i = t->bytes - 1; i >= 0; i--)
    322	        u = (u << 8) | p[i];
  ```

- **L440–445** · `for` · 6 行 · 嵌套0 · 函数 `index_of`

  ```c
    440	    for (; prop[i]; i++) {
    441	        if (prop[i] < '0' || prop[i] > '9')
    442	            return 0;
    443	        if (i > 9)
    444	            return 0;
    445	    }
  ```

- **L464–469** · `for` · 6 行 · 嵌套0 · 函数 `ta_sync_indices`

  ```c
    464	    for (i = 0; i < w->length; i++) {
    465	        snprintf(key, sizeof(key), "%u", (unsigned)i);
    466	        js_obj_set(js, w->self, key,
    467	                   ta_load(js, w->fd->bytes + w->offset + i * (size_t)k_ta[w->kind].bytes,
    468	                           w->kind));
    469	    }
  ```

- **L868–871** · `for` · 4 行 · 嵌套0 · 函数 `ta_build`

  ```c
    868	        for (i = 0; i < n; i++) {
    869	            TaView *w = (TaView *)out.obj->host_ptr;
    870	            ta_store(js, w->fd->bytes + (size_t)i * (size_t)esz, kind, js_iter_at(js, first, i));
    871	        }
  ```

- **L948–952** · `for` · 5 行 · 嵌套0 · 函数 `ta_slice_m`

  ```c
    948	    for (i = s; i < e; i++) {
    949	        TaView *d = (TaView *)out.obj->host_ptr;
    950	        ta_store(js, d->fd->bytes + (size_t)(i - s) * (size_t)esz, w->kind,
    951	                 ta_load(js, w->fd->bytes + w->offset + (size_t)i * (size_t)esz, w->kind));
    952	    }
  ```

- **L1019–1025** · `for` · 7 行 · 嵌套0 · 函数 `ta_copy_within`

  ```c
   1019	    for (i = 0; i < len && from + i < (int)w->length && to + i < (int)w->length; i++) {
   1020	        JsValue v =
   1021	            ta_load(js, w->fd->bytes + w->offset + (size_t)(from + i) * (size_t)k_ta[w->kind].bytes,
   1022	                    w->kind);
   1023	        ta_store(js, w->fd->bytes + w->offset + (size_t)(to + i) * (size_t)k_ta[w->kind].bytes,
   1024	                 w->kind, v);
   1025	    }
  ```

- **L1077–1078** · `for` · 2 行 · 嵌套0 · 函数 `dv_load_big`

  ```c
   1077	    for (i = 0; i < n; i++)
   1078	        snprintf(hex + i * 2, 3, "%02x", p[n - 1 - i]);
  ```

- **L1107–1118** · `for` · 12 行 · 嵌套0 · 函数 `dv_store_big`

  ```c
   1107	        for (i = 0; i < n; i++) {
   1108	            int idx = len - 2 - 2 * i;
   1109	            int hi = idx >= 0 ? ta_hexval(hex[idx]) : 0;
   1110	            int lo = idx + 1 >= 0 ? ta_hexval(hex[idx + 1]) : 0;
   1111	            unsigned int byte = (unsigned int)((hi << 4) | lo);
   1112	            if (neg) {
   1113	                unsigned int t = (~byte & 0xFFu) + borrow;
   1114	                byte = t & 0xFFu;
   1115	                borrow = t >> 8;
   1116	            }
   1117	            p[i] = (unsigned char)byte;
   1118	        }
  ```

- **L1173–1174** · `for` · 2 行 · 嵌套0 · 函数 `dv_get`

  ```c
   1173	    for (i = width - 1; i >= 0; i--)
   1174	        u = (u << 8) | p[i];
  ```

- **L1222–1223** · `for` · 2 行 · 嵌套0 · 函数 `dv_set`

  ```c
   1222	        for (i = 0; i < width; i++)
   1223	            p[i] = (unsigned char)((u >> (8 * i)) & 0xFF);
  ```

- **L1260–1262** · `for` · 3 行 · 嵌套0 · 函数 `ta_set_m`

  ```c
   1260	    for (i = 0; i < n; i++)
   1261	        ta_store(js, w->fd->bytes + w->offset + (size_t)(off + i) * (size_t)k_ta[w->kind].bytes,
   1262	                 w->kind, js_iter_at(js, src, i));
  ```

- **L1286–1288** · `for` · 3 行 · 嵌套0 · 函数 `ta_fill_m`

  ```c
   1286	    for (i = s; i < e; i++)
   1287	        ta_store(js, w->fd->bytes + w->offset + (size_t)i * (size_t)k_ta[w->kind].bytes,
   1288	                 w->kind, b_arg(a, argc, 0));
  ```

- **L1332–1336** · `for` · 5 行 · 嵌套0 · 函数 `ta_borrow_array_methods`

  ```c
   1332	    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
   1333	        JsValue f = js_obj_get(js, js->array_proto, names[i]);
   1334	        if (f.t == JS_OBJ)
   1335	            js_obj_set(js, proto, names[i], f);
   1336	    }
  ```

- **L1407–1424** · `for` · 18 行 · 嵌套0 · 函数 `ta_install_ctors`

  ```c
   1407	    for (k = 0; k < k_ta_count; k++) {
   1408	        TaCtor *c = (TaCtor *)hpe_js_alloc(js, sizeof(TaCtor));
   1409	        JsObj *proto = js_object_raw(js);
   1410	        JsObj *f = NULL;
   1411	        c->kind = k;
   1412	        c->proto = proto;
   1413	        proto->proto = js->ta_proto_base;
   1414	        proto->class_name = k_ta[k].name;
   1415	        f = js_native_new(js, ta_ctor, c);
   1416	        f->name = (char *)k_ta[k].name;
   1417	        js_obj_set(js, f, "name", js_string(js, k_ta[k].name));
   1418	        js_obj_set(js, f, "length", js_num(3));
   1419	        js_obj_set(js, f, "prototype", js_objval(proto));
   1420	        js_obj_set(js, f, "BYTES_PER_ELEMENT", js_num(k_ta[k].bytes));
   1421	        js_obj_set(js, proto, "constructor", js_objval(f));
   1422	        js_obj_set(js, proto, "BYTES_PER_ELEMENT", js_num(k_ta[k].bytes));
   1423	        js_obj_set(js, js->global_obj, k_ta[k].name, js_objval(f));
   1424	    }
  ```

#### `src/js/hpe_js_canvas.c`（3 个）

- **L356–359** · `for` · 4 行 · 嵌套0 · 函数 `ctx_get_image_data`

  ```c
    356	    for (i = 0; i < n; i++) {
    357	        snprintf(key, sizeof(key), "%d", i);
    358	        js_obj_set(js, data, key, js_num(buf[i]));
    359	    }
  ```

- **L405–408** · `for` · 4 行 · 嵌套0 · 函数 `ctx_put_image_data`

  ```c
    405	    for (i = 0; i < n; i++) {
    406	        snprintf(key, sizeof(key), "%d", i);
    407	        buf[i] = (uint8_t)js_to_number(js, js_obj_get(js, data.obj, key));
    408	    }
  ```

- **L572–574** · `for` · 3 行 · 嵌套0 · 函数 `hpe_js_canvas_get_context`

  ```c
    572	    for (m = ctx_methods; m->name; m++)
    573	        js_obj_set(js, obj.obj, m->name,
    574	                   js_objval(js_native_new(js, m->fn, (void *)m->ud)));
  ```

#### `src/js/hpe_js_date.c`（7 个）

- **L146–150** · `for` · 5 行 · 嵌套0 · 函数 `digits_in`

  ```c
    146	    for (i = 0; i < len; i++) {
    147	        if (s[i] < '0' || s[i] > '9')
    148	            return 0;
    149	        v = v * 10 + (s[i] - '0');
    150	    }
  ```

- **L225–229** · `while` · 5 行 · 嵌套0 · 函数 `parse_date_clock`

  ```c
    225	        while (*p >= '0' && *p <= '9') {
    226	            *ms += (*p - '0') * scale;
    227	            scale /= 10;
    228	            p++;
    229	        }
  ```

- **L286–287** · `while` · 2 行 · 嵌套0 · 函数 `parse_date_string`

  ```c
    286	    while (*p == ' ' || *p == '\t')
    287	        p++;
  ```

- **L300–301** · `while` · 2 行 · 嵌套0 · 函数 `parse_date_string`

  ```c
    300	    while (*p == ' ')
    301	        p++;
  ```

- **L852–853** · `for` · 2 行 · 嵌套0 · 函数 `set_fields`

  ```c
    852	    for (i = first_field; i < 7 && (i - first_field) < argc; i++)
    853	        f[i] = js_to_number(js, a[i - first_field]);
  ```

- **L1402–1403** · `for` · 2 行 · 嵌套0 · 函数 `date_def_methods`

  ```c
   1402	    for (i = 0; defs[i].name; i++)
   1403	        d_def(js, p, defs[i].name, defs[i].fn);
  ```

- **L1418–1422** · `for` · 5 行 · 嵌套0 · 函数 `date_def_aliases`

  ```c
   1418	    for (i = 0; i < n; i++) {
   1419	        const char *name = aliases[i][0];
   1420	        void *ud = strstr(name, "UTC") ? (void *)1 : NULL;
   1421	        def_alias(js, p, name, aliases[i][1], ud);
   1422	    }
  ```

#### `src/js/hpe_js_dom.c`（68 个）

- **L54–55** · `while` · 2 行 · 嵌套0 · 函数 `sb_add`

  ```c
     54	        while (sb->len + n + 1 > sb->cap)
     55	            sb->cap *= 2;
  ```

- **L133–135** · `for` · 3 行 · 嵌套0 · 函数 `capture_find`

  ```c
    133	    for (i = 0; i < HPE_CAPTURE_MAX; i++)
    134	        if (g_captures[i].node && g_captures[i].pointer_id == pointer_id)
    135	            return g_captures[i].node;
  ```

- **L145–152** · `for` · 8 行 · 嵌套0 · 函数 `capture_remove`

  ```c
    145	    for (i = 0; i < HPE_CAPTURE_MAX; i++) {
    146	        if (!g_captures[i].node || g_captures[i].pointer_id != pointer_id)
    147	            continue;
    148	        if (node && g_captures[i].node != node)
    149	            continue;
    150	        g_captures[i].node = NULL;
    151	        g_captures[i].pointer_id = 0;
    152	    }
  ```

- **L164–170** · `for` · 7 行 · 嵌套0 · 函数 `capture_set`

  ```c
    164	    for (i = 0; i < HPE_CAPTURE_MAX; i++) {
    165	        if (g_captures[i].node)
    166	            continue;
    167	        g_captures[i].node = node;
    168	        g_captures[i].pointer_id = pointer_id;
    169	        return;
    170	    }
  ```

- **L230–235** · `for` · 6 行 · 嵌套0 · 函数 `dt_clear_data`

  ```c
    230	    for (i = 0; i < n; i++) {
    231	        snprintf(key, sizeof(key), "%d", i);
    232	        snprintf(full, sizeof(full), "%s%s", HPE_DT_PREFIX,
    233	                 js_to_string(js, js_obj_get(js, types.obj, key)));
    234	        js_obj_delete(js, thisv.obj, full);
    235	    }
  ```

- **L249–253** · `for` · 5 行 · 嵌套0 · 函数 `transfer_type_add`

  ```c
    249	    for (i = 0; i < n; i++) {
    250	        snprintf(key, sizeof(key), "%d", i);
    251	        if (!strcmp(js_to_string(js, js_obj_get(js, arr, key)), fmt))
    252	            return;
    253	    }
  ```

- **L289–291** · `for` · 3 行 · 嵌套0 · 函数 `transfer_create`

  ```c
    289	    for (i = 0; methods[i].name; i++)
    290	        js_obj_set(js, o, methods[i].name,
    291	                   js_objval(js_native_new(js, methods[i].fn, NULL)));
  ```

- **L588–596** · `for` · 9 行 · 嵌套0 · 函数 `css_name_from_js`

  ```c
    588	    for (i = 0; jsname[i] && o + 2 < out_size; i++) {
    589	        char c = jsname[i];
    590	        if (c >= 'A' && c <= 'Z') {
    591	            out[o++] = '-';
    592	            out[o++] = (char)(c - 'A' + 'a');
    593	        } else {
    594	            out[o++] = c;
    595	        }
    596	    }
  ```

- **L612–619** · `for` · 8 行 · 嵌套0 · 函数 `collect_text`

  ```c
    612	    for (child = node->first_child; child; child = child->next_sibling) {
    613	        if (child->type == HPE_NODE_TEXT) {
    614	            if (child->text)
    615	                sb_add(sb, child->text, strlen(child->text));
    616	        } else if (child->type == HPE_NODE_ELEMENT) {
    617	            collect_text(child, sb);
    618	        }
    619	    }
  ```

- **L642–654** · `for` · 13 行 · 嵌套0 · 函数 `serialize_node`

  ```c
    642	    for (i = 0; i < node->attr_count; i++) {
    643	        /* the engine's form reset snapshots are implementation details: they
    644	         * must not leak into `innerHTML` (nor into `outerHTML` serialisations) */
    645	        if (!strcmp(node->attrs[i].name, "data-defval") ||
    646	            !strcmp(node->attrs[i].name, "data-defchk") ||
    647	            !strcmp(node->attrs[i].name, "data-defsel"))
    648	            continue;
    649	        sb_add(sb, " ", 1);
    650	        sb_add(sb, node->attrs[i].name, strlen(node->attrs[i].name));
    651	        sb_add(sb, "=\"", 2);
    652	        sb_add(sb, node->attrs[i].value, strlen(node->attrs[i].value));
    653	        sb_add(sb, "\"", 1);
    654	    }
  ```

- **L658–659** · `for` · 2 行 · 嵌套0 · 函数 `serialize_node`

  ```c
    658	        for (child = node->first_child; child; child = child->next_sibling)
    659	            serialize_node(child, sb);
  ```

- **L705–706** · `for` · 2 行 · 嵌套0 · 函数 `element_get_html`

  ```c
    705	    for (child = node->first_child; child; child = child->next_sibling)
    706	        serialize_node(child, &sb);
  ```

- **L725–729** · `for` · 5 行 · 嵌套0 · 函数 `node_replace_children_with_text`

  ```c
    725	    for (child = node->first_child; child; child = next) {
    726	        next = child->next_sibling;
    727	        hpe_dom_detach(child);
    728	        hpe_dom_free(child);
    729	    }
  ```

- **L752–756** · `for` · 5 行 · 嵌套0 · 函数 `node_set_inner_html`

  ```c
    752	    for (child = body ? body->first_child : NULL; child; child = next) {
    753	        next = child->next_sibling;
    754	        hpe_dom_detach(child);
    755	        hpe_dom_append(node, child);
    756	    }
  ```

- **L778–787** · `for` · 10 行 · 嵌套0 · 函数 `collect_elements`

  ```c
    778	    for (child = node->first_child; child; child = child->next_sibling) {
    779	        if (child->type != HPE_NODE_ELEMENT)
    780	            continue;
    781	        if (count >= *cap) {
    782	            *cap = *cap ? *cap * 2 : 64;
    783	            *out = (HpeDomNode **)realloc(*out, sizeof(HpeDomNode *) * (size_t)*cap);
    784	        }
    785	        (*out)[count++] = child;
    786	        count = collect_elements(child, out, cap, count);
    787	    }
  ```

- **L824–829** · `for` · 6 行 · 嵌套0 · 函数 `query_selector_impl`

  ```c
    824	        for (i = 0; i < count; i++) {
    825	            if (hpe_css_selector_matches(elems[i], sel, strlen(sel))) {
    826	                snprintf(key, sizeof(key), "%d", n++);
    827	                js_obj_set(js, arr, key, node_value(js, elems[i]));
    828	            }
    829	        }
  ```

- **L834–839** · `for` · 6 行 · 嵌套0 · 函数 `query_selector_impl`

  ```c
    834	        for (i = 0; i < count; i++) {
    835	            if (hpe_css_selector_matches(elems[i], sel, strlen(sel))) {
    836	                result = node_value(js, elems[i]);
    837	                break;
    838	            }
    839	        }
  ```

- **L869–885** · `while` · 17 行 · 嵌套0 · 函数 `dom_find_by_id`

  ```c
    869	    while (qh < qt) {
    870	        HpeDomNode *n = queue[qh++];
    871	        HpeDomNode *cur = NULL;
    872	        for (cur = n->first_child; cur; cur = cur->next_sibling) {
    873	            if (cur->type != HPE_NODE_ELEMENT)
    874	                continue;
    875	            const char *aid = hpe_dom_attr(cur, "id");
    876	            if (aid && strcmp(aid, id) == 0) {
    877	                found = cur;
    878	                break;
    879	            }
    880	            if (qt < qcap)
    881	                queue[qt++] = cur;
    882	        }
    883	        if (found)
    884	            break;
    885	    }
  ```

- **L872–882** · `for` · 11 行 · 嵌套1 · 函数 `dom_find_by_id`

  ```c
    872	        for (cur = n->first_child; cur; cur = cur->next_sibling) {
    873	            if (cur->type != HPE_NODE_ELEMENT)
    874	                continue;
    875	            const char *aid = hpe_dom_attr(cur, "id");
    876	            if (aid && strcmp(aid, id) == 0) {
    877	                found = cur;
    878	                break;
    879	            }
    880	            if (qt < qcap)
    881	                queue[qt++] = cur;
    882	        }
  ```

- **L1047–1050** · `for` · 4 行 · 嵌套0 · 函数 `write_args`

  ```c
   1047	    for (i = 0; i < argc; i++) {
   1048	        const char *s = js_to_string(js, args[i]);
   1049	        sb_add(&sb, s, strlen(s));
   1050	    }
  ```

- **L1379–1388** · `while` · 10 行 · 嵌套0 · 函数 `listener_remove`

  ```c
   1379	    while (*pp) {
   1380	        JsListener *l = *pp;
   1381	        if (!l->via_on && !strcmp(l->type, type) &&
   1382	            js_values_equal(js, l->handler, handler, 0)) {
   1383	            *pp = l->next;
   1384	            node->listeners = head;
   1385	            return;
   1386	        }
   1387	        pp = &l->next;
   1388	    }
  ```

- **L1721–1722** · `for` · 2 行 · 嵌套0 · 函数 `event_ctor_fields`

  ```c
   1721	    for (i = 0; nums[i]; i++)
   1722	        js_obj_set(js, o, nums[i], obj_field(js, init, nums[i], js_num(0)));
  ```

- **L1723–1725** · `for` · 3 行 · 嵌套0 · 函数 `event_ctor_fields`

  ```c
   1723	    for (i = 0; bools[i]; i++)
   1724	        js_obj_set(js, o, bools[i],
   1725	                   js_bool(js_truthy(obj_field(js, init, bools[i], js_bool(0)))));
  ```

- **L1726–1727** · `for` · 2 行 · 嵌套0 · 函数 `event_ctor_fields`

  ```c
   1726	    for (i = 0; strs[i]; i++)
   1727	        js_obj_set(js, o, strs[i], obj_field(js, init, strs[i], js_string(js, "")));
  ```

- **L1784–1786** · `for` · 3 行 · 嵌套0 · 函数 `install_event_constructors`

  ```c
   1784	    for (i = 0; classes[i]; i++)
   1785	        js_obj_set(js, js->global_obj, classes[i],
   1786	                   js_objval(js_native_new(js, native_event_ctor, (void *)classes[i])));
  ```

- **L2076–2079** · `for` · 4 行 · 嵌套0 · 函数 `dom_method_dispatch`

  ```c
   2076	    for (i = 0; dom_method_table[i].name; i++) {
   2077	        if (strcmp(m->method, dom_method_table[i].name) == 0)
   2078	            return dom_method_table[i].fn(js, m->node, args, argc);
   2079	    }
  ```

- **L2164–2166** · `for` · 3 行 · 嵌套0 · 函数 `on_prop_event`

  ```c
   2164	    for (i = 0; evts[i]; i++)
   2165	        if (!strcmp(prop + 2, evts[i]))
   2166	            return evts[i];
  ```

- **L2192–2199** · `while` · 8 行 · 嵌套0 · 函数 `listener_append_ex`

  ```c
   2192	        while (*pp) {
   2193	            JsListener *cur = *pp;
   2194	            if (cur->via_on && !strcmp(cur->type, type)) {
   2195	                *pp = cur->next;
   2196	                break;
   2197	            }
   2198	            pp = &cur->next;
   2199	        }
  ```

- **L2216–2217** · `while` · 2 行 · 嵌套0 · 函数 `listener_append_ex`

  ```c
   2216	        while (tail->next)
   2217	            tail = tail->next;
  ```

- **L2253–2255** · `for` · 3 行 · 嵌套0 · 函数 `on_handler_get`

  ```c
   2253	    for (l = node_listeners(node); l; l = l->next)
   2254	        if (l->via_on && !strcmp(l->type, type))
   2255	            return l->handler;
  ```

- **L2547–2566** · `while` · 20 行 · 嵌套0 · 函数 `fire_on_node`

  ```c
   2547	    while (*pp) {
   2548	        JsListener *l = *pp;
   2549	        int kind = l->capture ? FIRE_CAPTURE : FIRE_BUBBLE;
   2550	        if (strcmp(l->type, type) || !(mask & kind)) {
   2551	            pp = &l->next;
   2552	            continue;
   2553	        }
   2554	        if (l->once) {
   2555	            JsValue h = l->handler;
   2556	            *pp = l->next; /* unlink before the call; pp already points at the successor */
   2557	            node->listeners = head;
   2558	            hpe_js_call(js, h, node_value(js, node), args, 1);
   2559	        } else {
   2560	            hpe_js_call(js, l->handler, node_value(js, node), args, 1);
   2561	            pp = &l->next;
   2562	        }
   2563	        *fired = 1;
   2564	        if (propagation_stopped(js, ev))
   2565	            return 1;
   2566	    }
  ```

- **L2627–2630** · `while` · 4 行 · 嵌套0 · 函数 `hpe_js_dom_dispatch_ex`

  ```c
   2627	    while (node && depth < (int)(sizeof(chain) / sizeof(chain[0]))) {
   2628	        chain[depth++] = node;
   2629	        node = node->parent;
   2630	    }
  ```

- **L2631–2633** · `for` · 3 行 · 嵌套0 · 函数 `hpe_js_dom_dispatch_ex`

  ```c
   2631	    for (i = depth - 1; i >= 1; i--)
   2632	        if (fire_on_node(js, chain[i], type, FIRE_CAPTURE, args[0], &fired))
   2633	            return fired;
  ```

- **L2641–2643** · `for` · 3 行 · 嵌套0 · 函数 `hpe_js_dom_dispatch_ex`

  ```c
   2641	    for (i = 1; i < depth; i++)
   2642	        if (fire_on_node(js, chain[i], type, FIRE_BUBBLE, args[0], &fired))
   2643	            return fired;
  ```

- **L2743–2747** · `while` · 5 行 · 嵌套0 · 函数 `element_upper_tag`

  ```c
   2743	    while (t[u] && u + 1 < sizeof(upper)) {
   2744	        char c = t[u];
   2745	        upper[u] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
   2746	        u++;
   2747	    }
  ```

- **L3046–3051** · `for` · 6 行 · 嵌套0 · 函数 `node_children_array`

  ```c
   3046	    for (c = node->first_child; c; c = c->next_sibling) {
   3047	        if (elements_only && c->type != HPE_NODE_ELEMENT)
   3048	            continue;
   3049	        snprintf(key, sizeof(key), "%d", n++);
   3050	        js_obj_set(js, arr, key, node_value(js, c));
   3051	    }
  ```

- **L3096–3098** · `for` · 3 行 · 嵌套0 · 函数 `next_element`

  ```c
   3096	    for (c = node->next_sibling; c; c = c->next_sibling)
   3097	        if (c->type == HPE_NODE_ELEMENT)
   3098	            return c;
  ```

- **L3116–3118** · `for` · 3 行 · 嵌套0 · 函数 `prev_element`

  ```c
   3116	    for (c = p->first_child; c && c != node; c = c->next_sibling)
   3117	        if (c->type == HPE_NODE_ELEMENT)
   3118	            last = c;
  ```

- **L3171–3172** · `while` · 2 行 · 嵌套0 · 函数 `eg_first_element_child`

  ```c
   3171	    while (c && c->type != HPE_NODE_ELEMENT)
   3172	        c = c->next_sibling;
  ```

- **L3189–3191** · `for` · 3 行 · 嵌套0 · 函数 `eg_last_element_child`

  ```c
   3189	    for (c = node->first_child; c; c = c->next_sibling)
   3190	        if (c->type == HPE_NODE_ELEMENT)
   3191	            last = c;
  ```

- **L3228–3239** · `while` · 12 行 · 嵌套0 · 函数 `class_token_present`

  ```c
   3228	    while (*p) {
   3229	        const char *s = NULL;
   3230	        size_t len = 0;
   3231	        while (*p == ' ' || *p == '\t' || *p == '\n')
   3232	            p++;
   3233	        s = p;
   3234	        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
   3235	            p++;
   3236	        len = (size_t)(p - s);
   3237	        if (len == n && !strncmp(s, name, n))
   3238	            return 1;
   3239	    }
  ```

- **L3231–3232** · `while` · 2 行 · 嵌套1 · 函数 `class_token_present`

  ```c
   3231	        while (*p == ' ' || *p == '\t' || *p == '\n')
   3232	            p++;
  ```

- **L3234–3235** · `while` · 2 行 · 嵌套1 · 函数 `class_token_present`

  ```c
   3234	        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
   3235	            p++;
  ```

- **L3278–3297** · `for` · 20 行 · 嵌套0 · 函数 `class_attr_remove`

  ```c
   3278	    for (p = cur; *p;) {
   3279	        const char *s = NULL;
   3280	        size_t len = 0;
   3281	        while (*p == ' ' || *p == '\t' || *p == '\n')
   3282	            p++;
   3283	        s = p;
   3284	        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
   3285	            p++;
   3286	        len = (size_t)(p - s);
   3287	        if (len == 0)
   3288	            break;
   3289	        if (len == n && !strncmp(s, name, n))
   3290	            continue;
   3291	        if (o)
   3292	            buf[o++] = ' ';
   3293	        if (o + len < sizeof(buf)) {
   3294	            memcpy(buf + o, s, len);
   3295	            o += len;
   3296	        }
   3297	    }
  ```

- **L3281–3282** · `while` · 2 行 · 嵌套1 · 函数 `class_attr_remove`

  ```c
   3281	        while (*p == ' ' || *p == '\t' || *p == '\n')
   3282	            p++;
  ```

- **L3284–3285** · `while` · 2 行 · 嵌套1 · 函数 `class_attr_remove`

  ```c
   3284	        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
   3285	            p++;
  ```

- **L3321–3322** · `for` · 2 行 · 嵌套0 · 函数 `cl_add`

  ```c
   3321	    for (i = 0; i < argc; i++)
   3322	        class_attr_add(node, js_to_string(js, args[i]));
  ```

- **L3342–3343** · `for` · 2 行 · 嵌套0 · 函数 `cl_remove`

  ```c
   3342	    for (i = 0; i < argc; i++)
   3343	        class_attr_remove(node, js_to_string(js, args[i]));
  ```

- **L3417–3436** · `while` · 20 行 · 嵌套0 · 函数 `eg_class_list`

  ```c
   3417	    while (*p) {
   3418	        const char *s = NULL;
   3419	        char tok[128] = {0};
   3420	        char key[32] = {0};
   3421	        size_t len = 0;
   3422	        while (*p == ' ' || *p == '\t' || *p == '\n')
   3423	            p++;
   3424	        s = p;
   3425	        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
   3426	            p++;
   3427	        len = (size_t)(p - s);
   3428	        if (len == 0)
   3429	            break;
   3430	        if (len >= sizeof(tok))
   3431	            len = sizeof(tok) - 1;
   3432	        memcpy(tok, s, len);
   3433	        tok[len] = '\0';
   3434	        snprintf(key, sizeof(key), "%d", n++);
   3435	        js_obj_set(js, o, key, js_string(js, tok));
   3436	    }
  ```

- **L3422–3423** · `while` · 2 行 · 嵌套1 · 函数 `eg_class_list`

  ```c
   3422	        while (*p == ' ' || *p == '\t' || *p == '\n')
   3423	            p++;
  ```

- **L3425–3426** · `while` · 2 行 · 嵌套1 · 函数 `eg_class_list`

  ```c
   3425	        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
   3426	            p++;
  ```

- **L3454–3461** · `for` · 8 行 · 嵌套0 · 函数 `dataset_kebab`

  ```c
   3454	    for (p = prop; *p && o + 3 < n; p++) {
   3455	        if (*p >= 'A' && *p <= 'Z') {
   3456	            out[o++] = '-';
   3457	            out[o++] = (char)(*p - 'A' + 'a');
   3458	        } else {
   3459	            out[o++] = *p;
   3460	        }
   3461	    }
  ```

- **L3559–3568** · `while` · 10 行 · 嵌套0 · 函数 `collect_controls`

  ```c
   3559	    while (n) {
   3560	        if (n->type == HPE_NODE_ELEMENT && tag_is_form_control(n->tag)) {
   3561	            snprintf(key, sizeof(key), "%d", *count);
   3562	            js_obj_set(js, arr, key, node_value(js, n));
   3563	            (*count)++;
   3564	        }
   3565	        if (n->first_child)
   3566	            collect_controls(n->first_child, arr, js, count);
   3567	        n = n->next_sibling;
   3568	    }
  ```

- **L3577–3586** · `while` · 10 行 · 嵌套0 · 函数 `collect_by_tag`

  ```c
   3577	    while (n) {
   3578	        if (n->type == HPE_NODE_ELEMENT && n->tag && !strcmp(n->tag, tag)) {
   3579	            snprintf(key, sizeof(key), "%d", *count);
   3580	            js_obj_set(js, arr, key, node_value(js, n));
   3581	            (*count)++;
   3582	        }
   3583	        if (n->first_child)
   3584	            collect_by_tag(n->first_child, tag, arr, js, count);
   3585	        n = n->next_sibling;
   3586	    }
  ```

- **L3605–3614** · `for` · 10 行 · 嵌套0 · 函数 `eg_value`

  ```c
   3605	        for (c = node->first_child; c; c = c->next_sibling) {
   3606	            if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
   3607	                continue;
   3608	            if (hpe_dom_attr(c, "selected")) {
   3609	                v = hpe_dom_attr(c, "value");
   3610	                if (v)
   3611	                    return js_string(js, v);
   3612	                return element_get_text(js, c);
   3613	            }
   3614	        }
  ```

- **L3779–3784** · `for` · 6 行 · 嵌套0 · 函数 `element_vt_get`

  ```c
   3779	    for (i = 0; elem_get_table[i].name; i++) {
   3780	        if (!strcmp(prop, elem_get_table[i].name)) {
   3781	            *out = elem_get_table[i].fn(js, node, prop);
   3782	            return 1;
   3783	        }
   3784	    }
  ```

- **L3916–3933** · `for` · 18 行 · 嵌套0 · 函数 `select_set_value`

  ```c
   3916	    for (c = select->first_child; c; c = c->next_sibling) {
   3917	        const char *ov = NULL;
   3918	        if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
   3919	            continue;
   3920	        ov = hpe_dom_attr(c, "value");
   3921	        if ((ov && !strcmp(ov, value)) || (!ov && c->text && !strcmp(c->text, value))) {
   3922	            HpeDomNode *o = NULL;
   3923	            for (o = select->first_child; o; o = o->next_sibling) {
   3924	                if (o->type == HPE_NODE_ELEMENT && o->tag && !strcmp(o->tag, "option")) {
   3925	                    if (o == c)
   3926	                        hpe_dom_set_attr(o, "selected", "");
   3927	                    else
   3928	                        hpe_dom_remove_attr(o, "selected");
   3929	                }
   3930	            }
   3931	            return;
   3932	        }
   3933	    }
  ```

- **L3923–3930** · `for` · 8 行 · 嵌套1 · 函数 `select_set_value`

  ```c
   3923	            for (o = select->first_child; o; o = o->next_sibling) {
   3924	                if (o->type == HPE_NODE_ELEMENT && o->tag && !strcmp(o->tag, "option")) {
   3925	                    if (o == c)
   3926	                        hpe_dom_set_attr(o, "selected", "");
   3927	                    else
   3928	                        hpe_dom_remove_attr(o, "selected");
   3929	                }
   3930	            }
  ```

- **L3965–3968** · `for` · 4 行 · 嵌套0 · 函数 `fragment_vt_get`

  ```c
   3965	        for (c = node->first_child; c; c = c->next_sibling) {
   3966	            snprintf(key, sizeof(key), "%d", n++);
   3967	            js_obj_set(js, arr, key, node_value(js, c));
   3968	        }
  ```

- **L4340–4342** · `for` · 3 行 · 嵌套0 · 函数 `storage_slot`

  ```c
   4340	    for (i = 0; i < HPE_STORAGE_MAX; i++)
   4341	        if (g_storage[area][i].key[0] && !strcmp(g_storage[area][i].key, key))
   4342	            return i;
  ```

- **L4356–4358** · `for` · 3 行 · 嵌套0 · 函数 `storage_free`

  ```c
   4356	    for (i = 0; i < HPE_STORAGE_MAX; i++)
   4357	        if (!g_storage[area][i].key[0])
   4358	            return i;
  ```

- **L4393–4398** · `for` · 6 行 · 嵌套0 · 函数 `storage_vt_get`

  ```c
   4393	    for (m = 0; m < sizeof(storage_methods) / sizeof(storage_methods[0]); m++) {
   4394	        if (!strcmp(prop, storage_methods[m].name)) {
   4395	            *out = nat(js, storage_methods[m].fn, (void *)(size_t)area);
   4396	            return 1;
   4397	        }
   4398	    }
  ```

- **L4543–4544** · `for` · 2 行 · 嵌套0 · 函数 `storage_clear`

  ```c
   4543	    for (i = 0; i < HPE_STORAGE_MAX; i++)
   4544	        g_storage[area][i].key[0] = '\0';
  ```

- **L4576–4578** · `for` · 3 行 · 嵌套0 · 函数 `storage_count`

  ```c
   4576	    for (i = 0; i < HPE_STORAGE_MAX; i++)
   4577	        if (g_storage[area][i].key[0])
   4578	            n++;
  ```

- **L4593–4599** · `for` · 7 行 · 嵌套0 · 函数 `storage_key_at_index`

  ```c
   4593	    for (i = 0; i < HPE_STORAGE_MAX; i++) {
   4594	        if (!g_storage[area][i].key[0])
   4595	            continue;
   4596	        if (n == idx)
   4597	            return g_storage[area][i].key;
   4598	        n++;
   4599	    }
  ```

- **L4960–4969** · `for` · 10 行 · 嵌套0 · 函数 `computed_keyword_value`

  ```c
   4960	        for (i = 0; i < s->bg_layer_count && i < (int)(sizeof(s->bg_layers) / sizeof(s->bg_layers[0])); i++) {
   4961	            char one[96] = {0};
   4962	            bg_layer_css(&s->bg_layers[i].image, one, sizeof(one));
   4963	            if (used + strlen(one) + 3 >= n)
   4964	                break;
   4965	            out[used++] = ',';
   4966	            out[used++] = ' ';
   4967	            snprintf(out + used, n - used, "%s", one);
   4968	            used += strlen(one);
   4969	        }
  ```

- **L5026–5032** · `for` · 7 行 · 嵌套0 · 函数 `computed_box_value`

  ```c
   5026	        for (i = 0; i < sizeof(sides) / sizeof(sides[0]); i++) {
   5027	            if (!strcmp(prop, sides[i].name)) {
   5028	                HpeLength l = sides[i].which ? s->padding[i % 4] : s->margin[i % 4];
   5029	                len_to_css(l, out, n);
   5030	                return 1;
   5031	            }
   5032	        }
  ```

- **L5235–5251** · `for` · 17 行 · 嵌套0 · 函数 `install_window_globals`

  ```c
   5235	    for (i = 0; i < sizeof(globals) / sizeof(globals[0]); i++) {
   5236	        JsNativeFn fn = {0};
   5237	        void *ud = NULL;
   5238	        JsValue v = {0};
   5239	        if (globals[i].kind == 1)
   5240	            fn = dom_raf;
   5241	        else if (globals[i].kind == 2 || globals[i].kind == 3) {
   5242	            fn = dom_scroll_xy;
   5243	            ud = (void *)(intptr_t)(globals[i].kind - 2); /* scrollTo=0, scrollBy=1 */
   5244	        } else if (!strcmp(globals[i].name, "getComputedStyle"))
   5245	            fn = dom_get_computed_style;
   5246	        else
   5247	            fn = native_noop;
   5248	        v = nat(js, fn, ud);
   5249	        set_prop(js, win, globals[i].name, v);
   5250	        js_obj_set(js, js->global_obj, globals[i].name, v);
   5251	    }
  ```

#### `src/js/hpe_js_gc.c`（13 个）

- **L92–99** · `while` · 8 行 · 嵌套0 · 函数 `chunk_in_block`

  ```c
     92	    while (cursor < end) {
     93	        JsChunkHdr *h = (JsChunkHdr *)cursor;
     94	        if (!chunk_valid(h))
     95	            return NULL;
     96	        if ((char *)p >= cursor && (char *)p < cursor + sizeof(JsChunkHdr) + h->size)
     97	            return h;
     98	        cursor += sizeof(JsChunkHdr) + h->size;
     99	    }
  ```

- **L126–137** · `for` · 12 行 · 嵌套0 · 函数 `chunk_of`

  ```c
    126	    for (b = js->blocks; b; b = b->next) {
    127	        JsChunkHdr *h = NULL;
    128	        if (c < b->mem || c >= b->mem + b->used)
    129	            continue;
    130	        if (((uintptr_t)c - (uintptr_t)b->mem) % 8 != 0)
    131	            return chunk_in_block(b, p);
    132	        h = (JsChunkHdr *)c - 1;
    133	        if ((char *)h >= b->mem && chunk_valid(h) &&
    134	            (char *)h + sizeof(JsChunkHdr) + h->size <= b->mem + b->used)
    135	            return h;
    136	        return chunk_in_block(b, p);
    137	    }
  ```

- **L190–195** · `for` · 6 行 · 嵌套0 · 函数 `scan_range_internal`

  ```c
    190	    for (p = (char *)(((uintptr_t)lo + 7u) & ~(uintptr_t)7u);
    191	         p + sizeof(void *) <= (char *)hi; p += sizeof(void *)) {
    192	        void *cand = NULL;
    193	        memcpy(&cand, p, sizeof(cand));
    194	        chunk_mark(js, chunk_of(js, cand));
    195	    }
  ```

- **L220–223** · `while` · 4 行 · 嵌套0 · 函数 `work_drain`

  ```c
    220	    while (gc_work.count) {
    221	        JsChunkHdr *h = gc_work.items[--gc_work.count];
    222	        scan_range_internal(js, h + 1, (char *)(h + 1) + h->size);
    223	    }
  ```

- **L238–256** · `for` · 19 行 · 嵌套0 · 函数 `scan_fibers`

  ```c
    238	    for (b = js->blocks; b; b = b->next) {
    239	        char *cursor = b->mem;
    240	        char *end = b->mem + b->used;
    241	        while (cursor + sizeof(JsChunkHdr) <= end) {
    242	            JsChunkHdr *h = (JsChunkHdr *)cursor;
    243	            if (!chunk_valid(h))
    244	                break;
    245	            if (h->mark && h->tag == GC_T_GEN && js->gc_scan_gen) {
    246	                size_t before = gc_work.count;
    247	                js->gc_scan_gen(js, h + 1);
    248	                found += gc_work.count - before;
    249	            } else if (h->mark && h->tag == GC_T_ASYNC && js->gc_scan_async) {
    250	                size_t before = gc_work.count;
    251	                js->gc_scan_async(js, h + 1);
    252	                found += gc_work.count - before;
    253	            }
    254	            cursor += sizeof(JsChunkHdr) + h->size;
    255	        }
    256	    }
  ```

- **L241–255** · `while` · 15 行 · 嵌套1 · 函数 `scan_fibers`

  ```c
    241	        while (cursor + sizeof(JsChunkHdr) <= end) {
    242	            JsChunkHdr *h = (JsChunkHdr *)cursor;
    243	            if (!chunk_valid(h))
    244	                break;
    245	            if (h->mark && h->tag == GC_T_GEN && js->gc_scan_gen) {
    246	                size_t before = gc_work.count;
    247	                js->gc_scan_gen(js, h + 1);
    248	                found += gc_work.count - before;
    249	            } else if (h->mark && h->tag == GC_T_ASYNC && js->gc_scan_async) {
    250	                size_t before = gc_work.count;
    251	                js->gc_scan_async(js, h + 1);
    252	                found += gc_work.count - before;
    253	            }
    254	            cursor += sizeof(JsChunkHdr) + h->size;
    255	        }
  ```

- **L276–277** · `for` · 2 行 · 嵌套0 · 函数 `scan_dom_node`

  ```c
    276	    for (child = node->first_child; child; child = child->next_sibling)
    277	        scan_dom_node(js, child);
  ```

- **L305–306** · `for` · 2 行 · 嵌套0 · 函数 `gather_roots`

  ```c
    305	    for (m = js->modules; m; m = m->next)
    306	        scan_range_internal(js, m, (char *)m + sizeof(*m));
  ```

- **L322–332** · `for` · 11 行 · 嵌套0 · 函数 `sweep_clear_marks`

  ```c
    322	    for (b = js->blocks; b; b = b->next) {
    323	        char *cursor = b->mem;
    324	        char *end = b->mem + b->used;
    325	        while (cursor + sizeof(JsChunkHdr) <= end) {
    326	            JsChunkHdr *h = (JsChunkHdr *)cursor;
    327	            if (!chunk_valid(h))
    328	                break;
    329	            h->mark = 0;
    330	            cursor += sizeof(JsChunkHdr) + h->size;
    331	        }
    332	    }
  ```

- **L325–331** · `while` · 7 行 · 嵌套1 · 函数 `sweep_clear_marks`

  ```c
    325	        while (cursor + sizeof(JsChunkHdr) <= end) {
    326	            JsChunkHdr *h = (JsChunkHdr *)cursor;
    327	            if (!chunk_valid(h))
    328	                break;
    329	            h->mark = 0;
    330	            cursor += sizeof(JsChunkHdr) + h->size;
    331	        }
  ```

- **L368–393** · `for` · 26 行 · 嵌套0 · 函数 `sweep`

  ```c
    368	    for (b = js->blocks; b; b = b->next) {
    369	        char *cursor = b->mem;
    370	        char *end = b->mem + b->used;
    371	        JsChunkHdr *pending = NULL;
    372	        size_t pending_payload = 0;
    373	        while (cursor + sizeof(JsChunkHdr) <= end) {
    374	            JsChunkHdr *h = (JsChunkHdr *)cursor;
    375	            if (!chunk_valid(h))
    376	                break;
    377	            if (h->mark) {
    378	                if (pending) {
    379	                    sweep_free_run(js, pending, pending_payload, &freed);
    380	                    pending = NULL;
    381	                }
    382	                live += h->size;
    383	            } else if (!pending) {
    384	                pending = h;
    385	                pending_payload = h->size;
    386	            } else {
    387	                pending_payload += sizeof(JsChunkHdr) + h->size;
    388	            }
    389	            cursor += sizeof(JsChunkHdr) + h->size;
    390	        }
    391	        if (pending)
    392	            sweep_free_run(js, pending, pending_payload, &freed);
    393	    }
  ```

- **L373–390** · `while` · 18 行 · 嵌套1 · 函数 `sweep`

  ```c
    373	        while (cursor + sizeof(JsChunkHdr) <= end) {
    374	            JsChunkHdr *h = (JsChunkHdr *)cursor;
    375	            if (!chunk_valid(h))
    376	                break;
    377	            if (h->mark) {
    378	                if (pending) {
    379	                    sweep_free_run(js, pending, pending_payload, &freed);
    380	                    pending = NULL;
    381	                }
    382	                live += h->size;
    383	            } else if (!pending) {
    384	                pending = h;
    385	                pending_payload = h->size;
    386	            } else {
    387	                pending_payload += sizeof(JsChunkHdr) + h->size;
    388	            }
    389	            cursor += sizeof(JsChunkHdr) + h->size;
    390	        }
  ```

- **L421–425** · `for` · 5 行 · 嵌套0 · 函数 `hpe_js_gc_collect` ⚠ 无界循环

  ```c
    421	        for (;;) {
    422	            work_drain(js);
    423	            if (scan_fibers(js) == 0)
    424	                break;
    425	        }
  ```

#### `src/js/hpe_js_gen.c`（1 个）

- **L411–412** · `for` · 2 行 · 嵌套0 · 函数 `hpe_js_gen_create`

  ```c
    411	        for (i = 0; i < argc; i++)
    412	            g->args[i] = args[i];
  ```

#### `src/js/hpe_js_interp.c`（220 个）

- **L63–64** · `while` · 2 行 · 嵌套0 · 函数 `js_node_add`

  ```c
     63	        while (ncap < (size_t)parent->kid_count + 1)
     64	            ncap *= 2;
  ```

- **L296–297** · `for` · 2 行 · 嵌套0 · 函数 `array_of`

  ```c
    296	    for (i = 0; i < n; i++)
    297	        array_push_value(js, a, v[i]);
  ```

- **L315–319** · `while` · 5 行 · 嵌套0 · 函数 `is_digits`

  ```c
    315	    while (*s) {
    316	        if (*s < '0' || *s > '9')
    317	            return 0;
    318	        s++;
    319	    }
  ```

- **L336–341** · `while` · 6 行 · 嵌套0 · 函数 `utf8_len`

  ```c
    336	    while (*p) {
    337	        uint32_t cp = 0;
    338	        int k = hpe_utf8_next(p, &cp);
    339	        p += k > 0 ? k : 1;
    340	        n++;
    341	    }
  ```

- **L358–362** · `while` · 5 行 · 嵌套0 · 函数 `utf8_char_at`

  ```c
    358	    while (k < i && *p) {
    359	        uint32_t cp = 0;
    360	        p += hpe_utf8_next(p, &cp);
    361	        k++;
    362	    }
  ```

- **L488–496** · `for` · 9 行 · 嵌套0 · 函数 `js_settle_promise`

  ```c
    488	    for (; r; r = next) {
    489	        JsJob *j = NULL;
    490	        next = r->next;
    491	        j = job_new(js, JOB_REACTION);
    492	        j->reaction = r;
    493	        j->state = state;
    494	        j->value = value;
    495	        js_job_push(js, j);
    496	    }
  ```

- **L616–635** · `while` · 20 行 · 嵌套0 · 函数 `hpe_js_drain_jobs`

  ```c
    616	    while (js->jobs_head) {
    617	        JsJob *job = js->jobs_head;
    618	        js->jobs_head = job->next;
    619	        if (!js->jobs_head)
    620	            js->jobs_tail = NULL;
    621	        job->next = NULL;
    622	        if (job->kind == JOB_CALL) {
    623	            JsValue args[1] = {0};
    624	            int n = 0;
    625	            if (job->arg.t != JS_UNDEF) {
    626	                args[0] = job->arg;
    627	                n = 1;
    628	            }
    629	            call_value(js, NULL, job->fn, job->value, n ? args : NULL, n, 0);
    630	        } else if (job->kind == JOB_SETTLE) {
    631	            js_settle_promise(js, job->promise, job->state, job->value);
    632	        } else if (job->kind == JOB_REACTION) {
    633	            run_reaction(js, job->reaction, job->state, job->value);
    634	        }
    635	    }
  ```

- **L1085–1089** · `for` · 5 行 · 嵌套0 · 函数 `make_arguments_object`

  ```c
   1085	    for (i = 0; i < argc; i++) {
   1086	        char key[24] = {0};
   1087	        snprintf(key, sizeof(key), "%d", i);
   1088	        js_obj_set(js, o, key, args[i]);
   1089	    }
  ```

- **L1134–1154** · `for` · 21 行 · 嵌套0 · 函数 `bind_params`

  ```c
   1134	    for (i = 0; i < params->kid_count; i++) {
   1135	        JsNode *p = params->kids[i];
   1136	        JsValue v = i < argc ? args[i] : js_undef();
   1137	        if (!p)
   1138	            continue;
   1139	        if (p->kind == JS_N_PAT_REST) {
   1140	            JsObj *rest = js_array_new(js);
   1141	            int k = 0;
   1142	            for (k = i; k < argc; k++)
   1143	                array_push_value(js, rest, args[k]);
   1144	            bind_pattern(js, fenv, p->kids[0], js_objval(rest), 1);
   1145	            break;
   1146	        }
   1147	        if (p->kind == JS_N_PAT_DEFAULT) {
   1148	            if (v.t == JS_UNDEF)
   1149	                v = eval_expr(js, fenv, p->kids[1]);
   1150	            bind_pattern(js, fenv, p->kids[0], v, 1);
   1151	            continue;
   1152	        }
   1153	        bind_pattern(js, fenv, p, v, 1);
   1154	    }
  ```

- **L1142–1143** · `for` · 2 行 · 嵌套1 · 函数 `bind_params`

  ```c
   1142	            for (k = i; k < argc; k++)
   1143	                array_push_value(js, rest, args[k]);
  ```

- **L1314–1322** · `for` · 9 行 · 嵌套0 · 函数 `apply_class_fields`

  ```c
   1314	    for (i = 0; i < members->kid_count; i++) {
   1315	        JsNode *m = members->kids[i];
   1316	        if (m && m->op == JS_MEMBER_FIELD) {
   1317	            /* kids[0] = initialiser (may be NULL), kids[1] = computed key */
   1318	            JsValue v = (m->kid_count > 0 && m->kids[0]) ? eval_expr(js, fenv, m->kids[0])
   1319	                                                        : js_undef();
   1320	            member_set(js, fenv, instance, class_member_key(js, fenv, m), v, m->line);
   1321	        }
   1322	    }
  ```

- **L1386–1387** · `for` · 2 行 · 嵌套0 · 函数 `call_value`

  ```c
   1386	        for (i = 0; i < fn->bound_argc; i++)
   1387	            all[i] = fn->bound_args[i];
  ```

- **L1388–1389** · `for` · 2 行 · 嵌套0 · 函数 `call_value`

  ```c
   1388	        for (i = 0; i < argc; i++)
   1389	            all[fn->bound_argc + i] = args[i];
  ```

- **L1488–1489** · `for` · 2 行 · 嵌套0 · 函数 `js_construct`

  ```c
   1488	        for (i = 0; i < fn->bound_argc; i++)
   1489	            all[i] = fn->bound_args[i];
  ```

- **L1490–1491** · `for` · 2 行 · 嵌套0 · 函数 `js_construct`

  ```c
   1490	        for (i = 0; i < argc; i++)
   1491	            all[fn->bound_argc + i] = args[i];
  ```

- **L1527–1545** · `for` · 19 行 · 嵌套0 · 函数 `env_find_binding`

  ```c
   1527	    for (e = env; e; e = e->parent) {
   1528	        if (e->with_obj && js_obj_has(e->with_obj, name)) {
   1529	            /* Symbol.unscopables exempts the binding from the with object */
   1530	            JsValue unsc = js_obj_get(js, e->with_obj, "Symbol.unscopables");
   1531	            JsValue skip = (unsc.t == JS_OBJ && unsc.obj)
   1532	                               ? js_obj_get(js, unsc.obj, name)
   1533	                               : js_undef();
   1534	            if (!js_truthy(skip)) {
   1535	                *obj = e->with_obj;
   1536	                return BIND_WITH;
   1537	            }
   1538	        }
   1539	        for (i = 0; i < e->var_count; i++) {
   1540	            if (e->vars[i].name[0] == name[0] && strcmp(e->vars[i].name, name) == 0) {
   1541	                *slot = &e->vars[i].val;
   1542	                return BIND_SLOT;
   1543	            }
   1544	        }
   1545	    }
  ```

- **L1539–1544** · `for` · 6 行 · 嵌套1 · 函数 `env_find_binding`

  ```c
   1539	        for (i = 0; i < e->var_count; i++) {
   1540	            if (e->vars[i].name[0] == name[0] && strcmp(e->vars[i].name, name) == 0) {
   1541	                *slot = &e->vars[i].val;
   1542	                return BIND_SLOT;
   1543	            }
   1544	        }
  ```

- **L1647–1661** · `for` · 15 行 · 嵌套0 · 函数 `pattern_each_array`

  ```c
   1647	    for (i = 0; i < n; i++) {
   1648	        JsNode *el = pat->kids[i];
   1649	        if (!el)
   1650	            continue; /* elision: skip this index */
   1651	        if (el->kind == JS_N_PAT_REST) {
   1652	            JsObj *all = iter_expand(js, value);
   1653	            JsObj *rest = js_array_new(js);
   1654	            int k, len = array_length(js, all);
   1655	            for (k = i; k < len; k++)
   1656	                array_push_value(js, rest, array_get_index(js, all, k));
   1657	            apply(js, env, el->kids[0], js_objval(rest));
   1658	            break;
   1659	        }
   1660	        apply(js, env, el, js_iter_at(js, value, i));
   1661	    }
  ```

- **L1655–1656** · `for` · 2 行 · 嵌套1 · 函数 `pattern_each_array`

  ```c
   1655	            for (k = i; k < len; k++)
   1656	                array_push_value(js, rest, array_get_index(js, all, k));
  ```

- **L1681–1713** · `for` · 33 行 · 嵌套0 · 函数 `pattern_each_object` ⚠ 长体33行

  ```c
   1681	    for (i = 0; i < pat->kid_count; i++) {
   1682	        JsNode *pair = pat->kids[i];
   1683	        if (!pair)
   1684	            continue;
   1685	        if (pair->kind == JS_N_PAT_REST) {
   1686	            JsObj *rest = js_object_new(js);
   1687	            if (value.t == JS_OBJ && value.obj) {
   1688	                char **keys = NULL;
   1689	                int nk = 0, k = 0;
   1690	                js_obj_own_keys(value.obj, &keys, &nk);
   1691	                for (k = 0; k < nk; k++) {
   1692	                    if (exclude && js_obj_own_has(exclude, keys[k]))
   1693	                        continue;
   1694	                    js_obj_set(js, rest, keys[k],
   1695	                               member_get(js, env, value, keys[k], pair->line));
   1696	                }
   1697	                free(keys);
   1698	            }
   1699	            apply(js, env, pair->kids[0], js_objval(rest));
   1700	            continue;
   1701	        }
   1702	        /* `{a}` stores the key in pair->str; a bare `{a: b}` nests under kids[0] */
   1703	        if (pair->str && pair->str[0]) {
   1704	            JsValue v = member_get(js, env, value, pair->str, pair->line);
   1705	            if (exclude)
   1706	                js_obj_set(js, exclude, pair->str, js_bool(1));
   1707	            apply(js, env, pair->kids[0], v);
   1708	        } else if (pair->kind == JS_N_ASSIGN) {
   1709	            /* `{a = 1}` with no source property: the default is applied by the
   1710	             * caller's JS_N_PAT_DEFAULT arm, so seed an undefined value here */
   1711	            apply(js, env, pair->kids[0], js_undef());
   1712	        }
   1713	    }
  ```

- **L1691–1696** · `for` · 6 行 · 嵌套1 · 函数 `pattern_each_object`

  ```c
   1691	                for (k = 0; k < nk; k++) {
   1692	                    if (exclude && js_obj_own_has(exclude, keys[k]))
   1693	                        continue;
   1694	                    js_obj_set(js, rest, keys[k],
   1695	                               member_get(js, env, value, keys[k], pair->line));
   1696	                }
  ```

- **L1901–1903** · `for` · 3 行 · 嵌套0 · 函数 `js_instanceof`

  ```c
   1901	    for (o = obj.obj->proto; o; o = o->proto)
   1902	        if (o == proto)
   1903	            return js_bool(1);
  ```

- **L2630–2635** · `for` · 6 行 · 嵌套0 · 函数 `class_find_ctor_node`

  ```c
   2630	    for (i = 0; i < members->kid_count; i++) {
   2631	        JsNode *m = members->kids[i];
   2632	
   2633	        if (m && m->kind == JS_N_FUNC && class_member_kind(m) == K_CTOR)
   2634	            return m;
   2635	    }
  ```

- **L2688–2694** · `for` · 7 行 · 嵌套0 · 函数 `class_install_members`

  ```c
   2688	    for (i = 0; i < members->kid_count; i++) {
   2689	        JsNode *m = members->kids[i];
   2690	
   2691	        if (!m || class_member_kind(m) == K_CTOR)
   2692	            continue;
   2693	        class_install_member(js, env, m, proto, ctor);
   2694	    }
  ```

- **L2801–2841** · `for` · 41 行 · 嵌套0 · 函数 `object_literal` ⚠ 长体41行

  ```c
   2801	    for (i = 0; i < n->kid_count; i++) {
   2802	        JsNode *pair = n->kids[i];
   2803	        char *key = NULL;
   2804	        if (!pair)
   2805	            continue;
   2806	        if (pair->kind == JS_N_SPREAD) {
   2807	            JsValue src = eval_expr(js, env, pair->kids[0]);
   2808	            if (src.t == JS_OBJ && src.obj) {
   2809	                char **keys = NULL;
   2810	                int nk = 0, k = 0;
   2811	                js_obj_own_keys(src.obj, &keys, &nk);
   2812	                for (k = 0; k < nk; k++)
   2813	                    js_obj_set(js, o, keys[k], member_get(js, env, src, keys[k], pair->line));
   2814	                free(keys);
   2815	            }
   2816	            continue;
   2817	        }
   2818	        if (pair->op == JS_PROP_PROTO) {
   2819	            JsValue p = eval_expr(js, env, pair->kids[0]);
   2820	            if (p.t == JS_OBJ)
   2821	                o->proto = p.obj;
   2822	            continue;
   2823	        }
   2824	        /* a computed key is stored as a synthetic JS_N_BLOCK child marker:
   2825	         * the parser puts the key expression as kids[1] for computed names and
   2826	         * leaves kids[0] as the value/method. */
   2827	        key = pair->kid_count > 1 ? key_of_value(js, eval_expr(js, env, pair->kids[1]))
   2828	                                  : (pair->str ? pair->str : "");
   2829	        if (pair->op == JS_PROP_GET)
   2830	            js_obj_set_accessor(js, o, key, make_method(js, env, pair->kids[0]), js_undef());
   2831	        else if (pair->op == JS_PROP_SET)
   2832	            js_obj_set_accessor(js, o, key, js_undef(), make_method(js, env, pair->kids[0]));
   2833	        else if (pair->op == JS_PROP_METHOD)
   2834	            js_obj_set(js, o, key, make_method(js, env, pair->kids[0]));
   2835	        else {
   2836	            JsNode *val = pair->kids[0];
   2837	            if (val && val->kind == JS_N_PAT_DEFAULT)
   2838	                val = val->kids[1];
   2839	            js_obj_set(js, o, key, eval_expr(js, env, val));
   2840	        }
   2841	    }
  ```

- **L2812–2813** · `for` · 2 行 · 嵌套1 · 函数 `object_literal`

  ```c
   2812	                for (k = 0; k < nk; k++)
   2813	                    js_obj_set(js, o, keys[k], member_get(js, env, src, keys[k], pair->line));
  ```

- **L2865–2866** · `for` · 2 行 · 嵌套0 · 函数 `template_eval`

  ```c
   2865	    for (i = 0; i < nchunks; i++)
   2866	        total += strlen(chunks->kids[i]->str ? chunks->kids[i]->str : "");
  ```

- **L2867–2868** · `for` · 2 行 · 嵌套0 · 函数 `template_eval`

  ```c
   2867	    for (i = 0; i < nexpr; i++)
   2868	        total += strlen(js_to_string(js, eval_expr(js, env, n->kids[i + 1])));
  ```

- **L2870–2881** · `for` · 12 行 · 嵌套0 · 函数 `template_eval`

  ```c
   2870	    for (i = 0; i < nchunks; i++) {
   2871	        const char *s = chunks->kids[i]->str ? chunks->kids[i]->str : "";
   2872	        size_t sl = strlen(s);
   2873	        memcpy(out + o, s, sl);
   2874	        o += sl;
   2875	        if (i < nexpr) {
   2876	            char *s2 = js_to_string(js, eval_expr(js, env, n->kids[i + 1]));
   2877	            size_t sl2 = strlen(s2);
   2878	            memcpy(out + o, s2, sl2);
   2879	            o += sl2;
   2880	        }
   2881	    }
  ```

- **L2932–2933** · `while` · 2 行 · 嵌套0 · 函数 `eval_super_member`

  ```c
   2932	    while (e && !e->has_home)
   2933	        e = e->parent;
  ```

- **L3019–3030** · `for` · 12 行 · 嵌套0 · 函数 `args_build`

  ```c
   3019	    for (i = first; i < n->kid_count; i++) {
   3020	        JsNode *a = n->kids[i];
   3021	        if (a && a->kind == JS_N_SPREAD) {
   3022	            JsValue v = eval_expr(js, env, a->kids[0]);
   3023	            JsObj *sp = iter_expand(js, v);
   3024	            int k, len = array_length(js, sp);
   3025	            for (k = 0; k < len; k++)
   3026	                args_push(al, js, array_get_index(js, sp, k));
   3027	        } else {
   3028	            args_push(al, js, eval_expr(js, env, a));
   3029	        }
   3030	    }
  ```

- **L3025–3026** · `for` · 2 行 · 嵌套1 · 函数 `args_build`

  ```c
   3025	            for (k = 0; k < len; k++)
   3026	                args_push(al, js, array_get_index(js, sp, k));
  ```

- **L3092–3093** · `while` · 2 行 · 嵌套0 · 函数 `super_call`

  ```c
   3092	    while (e && !e->has_home)
   3093	        e = e->parent;
  ```

- **L3108–3109** · `for` · 2 行 · 嵌套0 · 函数 `super_call`

  ```c
   3108	    for (e = env; e && !e->has_new_target; e = e->parent)
   3109	        ;
  ```

- **L3184–3187** · `for` · 4 行 · 嵌套0 · 函数 `tagged_template_eval`

  ```c
   3184	    for (i = 0; i < n->kids[1]->kid_count; i++) {
   3185	        array_push_value(js, strings, js_string(js, n->kids[1]->kids[i]->str));
   3186	        array_push_value(js, rawarr, js_string(js, n->kids[2]->kids[i]->str));
   3187	    }
  ```

- **L3193–3194** · `for` · 2 行 · 嵌套0 · 函数 `tagged_template_eval`

  ```c
   3193	    for (i = 0; i < nsub; i++)
   3194	        args[i + 1] = eval_expr(js, env, n->kids[3 + i]);
  ```

- **L3374–3389** · `for` · 16 行 · 嵌套0 · 函数 `eval_array_literal`

  ```c
   3374	    for (i = 0; i < n->kid_count; i++) {
   3375	        JsNode *item = n->kids[i];
   3376	        if (!item) {
   3377	            array_push_value(js, arr, js_undef());
   3378	            continue;
   3379	        }
   3380	        if (item->kind == JS_N_SPREAD) {
   3381	            JsValue v = eval_expr(js, env, item->kids[0]);
   3382	            JsObj *sp = iter_expand(js, v);
   3383	            int k, len = array_length(js, sp);
   3384	            for (k = 0; k < len; k++)
   3385	                array_push_value(js, arr, array_get_index(js, sp, k));
   3386	        } else {
   3387	            array_push_value(js, arr, eval_expr(js, env, item));
   3388	        }
   3389	    }
  ```

- **L3384–3385** · `for` · 2 行 · 嵌套1 · 函数 `eval_array_literal`

  ```c
   3384	            for (k = 0; k < len; k++)
   3385	                array_push_value(js, arr, array_get_index(js, sp, k));
  ```

- **L3485–3487** · `while` · 3 行 · 嵌套0 · 函数 `eval_yield`

  ```c
   3485	        while (hpe_js_gen_pull(js, v.obj, &res)) {
   3486	            hpe_js_gen_suspend(js, js_obj_get(js, res.obj, "value"));
   3487	        }
  ```

- **L3496–3498** · `for` · 3 行 · 嵌套0 · 函数 `eval_yield`

  ```c
   3496	        for (k = 0; k < len; k++) {
   3497	            hpe_js_gen_suspend(js, js_iter_at(js, v, k));
   3498	        }
  ```

- **L3550–3551** · `while` · 2 行 · 嵌套0 · 函数 `eval_this`

  ```c
   3550	    while (e && !e->has_this)
   3551	        e = e->parent;
  ```

- **L3574–3575** · `for` · 2 行 · 嵌套0 · 函数 `eval_seq`

  ```c
   3574	    for (i = 0; i < n->kid_count; i++)
   3575	        v = eval_expr(js, env, n->kids[i]);
  ```

- **L3692–3693** · `while` · 2 行 · 嵌套0 · 函数 `new_target_eval`

  ```c
   3692	    while (e && !e->has_new_target)
   3693	        e = e->parent;
  ```

- **L3851–3854** · `for` · 4 行 · 嵌套0 · 函数 `eval_expr`

  ```c
   3851	    for (i = 0; i < sizeof(k_eval_table) / sizeof(k_eval_table[0]); i++) {
   3852	        if (k_eval_table[i].kind == n->kind)
   3853	            return k_eval_table[i].fn(js, env, n);
   3854	    }
  ```

- **L3885–3898** · `for` · 14 行 · 嵌套0 · 函数 `hoist_decls`

  ```c
   3885	            for (i = 0; i < n->kid_count; i++) {
   3886	                JsNode *one = n->kids[i];
   3887	                JsNode *id = NULL;
   3888	                if (!one)
   3889	                    continue;
   3890	                /* `var a = 1` wraps the binding in an assignment; the `for (var a
   3891	                 * of ...)` form stores the naked binding as the single child */
   3892	                if (one->kind == JS_N_IDENT)
   3893	                    id = one;
   3894	                else if (one->kid_count > 0 && one->kids[0])
   3895	                    id = one->kids[0];
   3896	                if (id && id->kind == JS_N_IDENT && id->str)
   3897	                    js_env_define(js, env, id->str, js_undef());
   3898	            }
  ```

- **L3913–3914** · `for` · 2 行 · 嵌套0 · 函数 `hoist_decls`

  ```c
   3913	        for (i = 0; i < n->kid_count; i++)
   3914	            hoist_decls(js, env, n->kids[i]);
  ```

- **L3969–3984** · `for` · 16 行 · 嵌套0 · 函数 `exec_var_decl`

  ```c
   3969	    for (i = 0; i < n->kid_count; i++) {
   3970	        JsNode *one = n->kids[i];
   3971	        JsValue v = js_undef();
   3972	        if (!one || !one->kids[0])
   3973	            continue;
   3974	        if (one->kids[1])
   3975	            v = eval_expr(js, env, one->kids[1]);
   3976	        if (one->kids[0]->kind == JS_N_IDENT) {
   3977	            if (n->str && !strcmp(n->str, "var"))
   3978	                declare_var_upward(js, env, one->kids[0]->str, v);
   3979	            else
   3980	                js_env_declare(js, env, one->kids[0]->str, v);
   3981	        } else {
   3982	            bind_pattern(js, env, one->kids[0], v, 1);
   3983	        }
   3984	    }
  ```

- **L4003–4007** · `for` · 5 行 · 嵌套0 · 函数 `exec_block`

  ```c
   4003	    for (i = 0; i < n->kid_count; i++) {
   4004	        flow = exec_stmt(js, env, n->kids[i]);
   4005	        if (flow.action != FLOW_NONE)
   4006	            return flow;
   4007	    }
  ```

- **L4045–4047** · `for` · 3 行 · 嵌套0 · 函数 `label_matches`

  ```c
   4045	    for (i = 0; i < nlabels; i++)
   4046	        if (labels[i] && !strcmp(labels[i], name))
   4047	            return 1;
  ```

- **L4167–4173** · `while` · 7 行 · 嵌套0 · 函数 `exec_while`

  ```c
   4167	    while (js_truthy(eval_expr(js, env, n->kids[0]))) {
   4168	        int act = loop_body_step(js, env, NULL, js_undef(), n->kids[1], labels, nlabels, out);
   4169	        if (act == 1)
   4170	            return flow_none();
   4171	        if (act == 2)
   4172	            return *out;
   4173	    }
  ```

- **L4197–4203** · `do` · 7 行 · 嵌套0 · 函数 `exec_do`

  ```c
   4197	    do {
   4198	        int act = loop_body_step(js, env, NULL, js_undef(), n->kids[0], labels, nlabels, out);
   4199	        if (act == 1)
   4200	            return flow_none();
   4201	        if (act == 2)
   4202	            return *out;
   4203	    } while (js_truthy(eval_expr(js, env, n->kids[1])));
  ```

- **L4203–4203** · `while` · 1 行 · 嵌套0 · 函数 `exec_do`

  ```c
   4203	    } while (js_truthy(eval_expr(js, env, n->kids[1])));
  ```

- **L4243–4257** · `for` · 15 行 · 嵌套0 · 函数 `exec_for` ⚠ 无界循环

  ```c
   4243	    for (;;) {
   4244	        Flow f = {0};
   4245	        int act = 0;
   4246	
   4247	        if (test && !js_truthy(eval_expr(js, lenv, test)))
   4248	            break;
   4249	        f = exec_stmt(js, lenv, body);
   4250	        act = loop_flow(f, labels, nlabels, out);
   4251	        if (act == 1)
   4252	            return flow_none();
   4253	        if (act == 2)
   4254	            return *out;
   4255	        if (update)
   4256	            eval_expr(js, lenv, update);
   4257	    }
  ```

- **L4319–4332** · `while` · 14 行 · 嵌套0 · 函数 `iter_protocol_collect`

  ```c
   4319	    while (it.t == JS_OBJ && it.obj) {
   4320	        JsValue nx = member_get(js, NULL, it, "next", 0);
   4321	        JsValue r = {0}, done = {0}, val = {0};
   4322	        if (!js_is_callable(nx))
   4323	            break;
   4324	        r = js_invoke(js, nx, it, NULL, 0, 0);
   4325	        if (r.t != JS_OBJ || !r.obj)
   4326	            break;
   4327	        done = js_obj_get(js, r.obj, "done");
   4328	        val = js_obj_get(js, r.obj, "value");
   4329	        if (js_truthy(done))
   4330	            break;
   4331	        array_push_value(js, arr, val);
   4332	    }
  ```

- **L4350–4353** · `while` · 4 行 · 嵌套0 · 函数 `iter_collect`

  ```c
   4350	    while (hpe_js_gen_pull(js, v, &res)) {
   4351	        JsValue val = js_obj_get(js, res.obj, "value");
   4352	        array_push_value(js, arr, val);
   4353	    }
  ```

- **L4377–4378** · `for` · 2 行 · 嵌套0 · 函数 `iter_expand`

  ```c
   4377	    for (k = 0; k < len; k++)
   4378	        array_push_value(js, arr, js_iter_at(js, v, k));
  ```

- **L4429–4448** · `for` · 20 行 · 嵌套0 · 函数 `exec_forawait`

  ```c
   4429	    for (steps = 0; steps < 1000000; steps++) {
   4430	        JsValue nx = member_get(js, NULL, iter, "next", 0);
   4431	        JsValue r = {0}, val = {0}, done = {0};
   4432	        int act = 0;
   4433	        if (!js_is_callable(nx))
   4434	            break;
   4435	        r = js_invoke(js, nx, iter, NULL, 0, 0);
   4436	        r = hpe_js_await(js, r);
   4437	        if (r.t != JS_OBJ || !r.obj)
   4438	            break;
   4439	        done = js_obj_get(js, r.obj, "done");
   4440	        val = hpe_js_await(js, js_obj_get(js, r.obj, "value"));
   4441	        if (js_truthy(done))
   4442	            break;
   4443	        act = loop_body_step(js, env, n->kids[0], val, n->kids[2], labels, nlabels, out);
   4444	        if (act == 1)
   4445	            return flow_none();
   4446	        if (act == 2)
   4447	            return *out;
   4448	    }
  ```

- **L4480–4487** · `while` · 8 行 · 嵌套0 · 函数 `exec_forof`

  ```c
   4480	        while (hpe_js_gen_pull(js, it.obj, &res)) {
   4481	            int act = loop_body_step(js, env, n->kids[0], js_obj_get(js, res.obj, "value"),
   4482	                                     n->kids[2], labels, nlabels, out);
   4483	            if (act == 1)
   4484	                return flow_none();
   4485	            if (act == 2)
   4486	                return *out;
   4487	        }
  ```

- **L4493–4500** · `for` · 8 行 · 嵌套0 · 函数 `exec_forof`

  ```c
   4493	        for (i = 0; i < len; i++) {
   4494	            int act = loop_body_step(js, env, n->kids[0], array_get_index(js, arr, i),
   4495	                                     n->kids[2], labels, nlabels, out);
   4496	            if (act == 1)
   4497	                return flow_none();
   4498	            if (act == 2)
   4499	                return *out;
   4500	        }
  ```

- **L4505–4512** · `for` · 8 行 · 嵌套0 · 函数 `exec_forof`

  ```c
   4505	        for (i = 0; i < len; i++) {
   4506	            int act = loop_body_step(js, env, n->kids[0], js_iter_at(js, it, i), n->kids[2],
   4507	                                     labels, nlabels, out);
   4508	            if (act == 1)
   4509	                return flow_none();
   4510	            if (act == 2)
   4511	                return *out;
   4512	        }
  ```

- **L4540–4551** · `for` · 12 行 · 嵌套0 · 函数 `exec_forin_string`

  ```c
   4540	    for (i = 0; i < len; i++) {
   4541	        char buf[32] = {0};
   4542	        int act = 0;
   4543	
   4544	        snprintf(buf, sizeof(buf), "%d", i);
   4545	        act = loop_body_step(js, env, n->kids[0], js_string(js, buf), n->kids[2], labels, nlabels,
   4546	                             out);
   4547	        if (act == 1)
   4548	            return flow_none();
   4549	        if (act == 2)
   4550	            return *out;
   4551	    }
  ```

- **L4580–4587** · `for` · 8 行 · 嵌套0 · 函数 `exec_forin_object`

  ```c
   4580	    for (k = 0; k < nk; k++) {
   4581	        int act = loop_body_step(js, env, n->kids[0], js_string(js, keys[k]), n->kids[2], labels,
   4582	                                 nlabels, out);
   4583	        if (act != 0) {
   4584	            free(keys);
   4585	            return act == 1 ? flow_none() : *out;
   4586	        }
   4587	    }
  ```

- **L4835–4845** · `for` · 11 行 · 嵌套0 · 函数 `exec_switch`

  ```c
   4835	    for (i = 1; i < n->kid_count; i++) {
   4836	        JsNode *clause = n->kids[i];
   4837	        JsNode *label = clause->kids[0];
   4838	
   4839	        if (!label) {
   4840	            default_idx = i;
   4841	            continue;
   4842	        }
   4843	        if (matched < 0 && js_values_equal(js, test, eval_expr(js, senv, label), 1))
   4844	            matched = i;
   4845	    }
  ```

- **L4850–4866** · `for` · 17 行 · 嵌套0 · 函数 `exec_switch`

  ```c
   4850	    for (i = matched; i < n->kid_count; i++) {
   4851	        JsNode *clause = n->kids[i];
   4852	        int k = 0;
   4853	
   4854	        for (k = 1; k < clause->kid_count; k++) {
   4855	            Flow f = exec_stmt(js, senv, clause->kids[k]);
   4856	
   4857	            if (f.action == FLOW_RETURN)
   4858	                return f;
   4859	            /* an unlabelled break leaves the switch itself */
   4860	            if (f.action == FLOW_BREAK) {
   4861	                if (f.label)
   4862	                    return f;
   4863	                return none;
   4864	            }
   4865	        }
   4866	    }
  ```

- **L4854–4865** · `for` · 12 行 · 嵌套1 · 函数 `exec_switch`

  ```c
   4854	        for (k = 1; k < clause->kid_count; k++) {
   4855	            Flow f = exec_stmt(js, senv, clause->kids[k]);
   4856	
   4857	            if (f.action == FLOW_RETURN)
   4858	                return f;
   4859	            /* an unlabelled break leaves the switch itself */
   4860	            if (f.action == FLOW_BREAK) {
   4861	                if (f.label)
   4862	                    return f;
   4863	                return none;
   4864	            }
   4865	        }
  ```

- **L4893–4896** · `while` · 4 行 · 嵌套0 · 函数 `exec_label`

  ```c
   4893	        while (cur && cur->kind == JS_N_LABEL && depth < 32) {
   4894	            stack[depth++] = cur->str;
   4895	            cur = cur->kids[0];
   4896	        }
  ```

- **L5104–5108** · `for` · 5 行 · 嵌套0 · 函数 `var_scope_of`

  ```c
   5104	    for (e = env; e; e = e->parent) {
   5105	        if (e->is_var_scope)
   5106	            return e;
   5107	        last = e;
   5108	    }
  ```

- **L5146–5157** · `for` · 12 行 · 嵌套0 · 函数 `hoist_decls_into`

  ```c
   5146	            for (i = 0; i < n->kid_count; i++) {
   5147	                JsNode *one = n->kids[i];
   5148	                JsNode *id = NULL;
   5149	                if (!one)
   5150	                    continue;
   5151	                if (one->kind == JS_N_IDENT)
   5152	                    id = one;
   5153	                else if (one->kid_count > 0 && one->kids[0])
   5154	                    id = one->kids[0];
   5155	                if (id && id->kind == JS_N_IDENT && id->str && !js_env_has_local(env, id->str))
   5156	                    js_env_define(js, env, id->str, js_undef());
   5157	            }
  ```

- **L5171–5172** · `for` · 2 行 · 嵌套0 · 函数 `hoist_decls_into`

  ```c
   5171	        for (i = 0; i < n->kid_count; i++)
   5172	            hoist_decls_into(js, env, n->kids[i], with_funcs);
  ```

- **L5232–5235** · `for` · 4 行 · 嵌套0 · 函数 `exec_stmt`

  ```c
   5232	    for (i = 0; i < sizeof(k_stmt_table) / sizeof(k_stmt_table[0]); i++) {
   5233	        if (k_stmt_table[i].kind == n->kind)
   5234	            return k_stmt_table[i].fn(js, env, n);
   5235	    }
  ```

- **L5258–5260** · `for` · 3 行 · 嵌套0 · 函数 `module_find`

  ```c
   5258	    for (m = js->modules; m; m = m->next)
   5259	        if (!strcmp(m->path, path))
   5260	            return m;
  ```

- **L5373–5375** · `for` · 3 行 · 嵌套0 · 函数 `module_run`

  ```c
   5373	    for (i = 0; i < prog->kid_count; i++)
   5374	        if (prog->kids[i] && prog->kids[i]->kind == JS_N_IMPORT)
   5375	            import_stmt(js, m->env, prog->kids[i]);
  ```

- **L5377–5383** · `for` · 7 行 · 嵌套0 · 函数 `module_run`

  ```c
   5377	    for (i = 0; i < prog->kid_count; i++) {
   5378	        JsNode *st = prog->kids[i];
   5379	        if (!st || st->kind == JS_N_IMPORT)
   5380	            continue;
   5381	        if (exec_stmt(js, m->env, st).action != FLOW_NONE)
   5382	            break;
   5383	    }
  ```

- **L5429–5436** · `for` · 8 行 · 嵌套0 · 函数 `ns_define_local_decl`

  ```c
   5429	        for (k = 0; k < d->kid_count; k++) {
   5430	            JsNode *one = d->kids[k];
   5431	            if (one && one->kids[0] && one->kids[0]->kind == JS_N_IDENT) {
   5432	                JsValue *slot = js_env_lookup(env, one->kids[0]->str);
   5433	                if (slot)
   5434	                    ns_define(js, m, one->kids[0]->str, *slot);
   5435	            }
   5436	        }
  ```

- **L5500–5510** · `for` · 11 行 · 嵌套0 · 函数 `ns_fill_reexport`

  ```c
   5500	    for (k = 0; list && k < list->kid_count; k++) {
   5501	        JsNode *pair = list->kids[k];
   5502	        const char *exported = (pair->kids[0] && pair->kids[0]->str) ? pair->kids[0]->str
   5503	                                                                    : pair->str;
   5504	        if (from)
   5505	            ns_define(js, m, exported, js_obj_get(js, from->ns, pair->str));
   5506	        else {
   5507	            JsValue *slot = js_env_lookup(env, pair->str);
   5508	            ns_define(js, m, exported, slot ? *slot : js_undef());
   5509	        }
   5510	    }
  ```

- **L5538–5542** · `for` · 5 行 · 嵌套0 · 函数 `ns_fill_star`

  ```c
   5538	    for (k = 0; k < nk; k++) {
   5539	        if (ex->num && !strcmp(keys[k], "default"))
   5540	            continue;
   5541	        ns_define(js, m, keys[k], js_obj_get(js, from->ns, keys[k]));
   5542	    }
  ```

- **L5562–5573** · `for` · 12 行 · 嵌套0 · 函数 `module_fill_ns`

  ```c
   5562	    for (i = 0; i < prog->kid_count; i++) {
   5563	        JsNode *ex = prog->kids[i];
   5564	        if (!ex || ex->kind != JS_N_EXPORT)
   5565	            continue;
   5566	        switch (ex->op) {
   5567	        case 0: ns_fill_local(js, m, env, ex); break;
   5568	        case 1: ns_fill_default(js, m, env); break;
   5569	        case 2: ns_fill_reexport(js, m, env, ex); break;
   5570	        case 3: ns_fill_star(js, m, ex); break;
   5571	        default: break;
   5572	        }
   5573	    }
  ```

- **L5655–5668** · `for` · 14 行 · 嵌套0 · 函数 `import_stmt`

  ```c
   5655	        for (i = 0; list && i < list->kid_count; i++) {
   5656	            JsNode *pair = list->kids[i];
   5657	            if (!pair)
   5658	                continue;
   5659	            if (pair->op == 2) {
   5660	                js_env_declare(js, env, pair->str, js_objval(m->ns));
   5661	            } else if (pair->op == 1) {
   5662	                js_env_declare(js, env, pair->str, js_obj_get(js, m->ns, "default"));
   5663	            } else {
   5664	                const char *src = (pair->kids[0] && pair->kids[0]->str) ? pair->kids[0]->str
   5665	                                                                       : pair->str;
   5666	                js_env_declare(js, env, pair->str, js_obj_get(js, m->ns, src));
   5667	            }
   5668	        }
  ```

- **L5804–5809** · `for` · 6 行 · 嵌套0 · 函数 `native_console`

  ```c
   5804	    for (i = 0; i < argc; i++) {
   5805	        char *s = js_to_string(js, args[i]);
   5806	        if (i)
   5807	            fputc(' ', out);
   5808	        fputs(s ? s : "", out);
   5809	    }
  ```

- **L5949–5952** · `for` · 4 行 · 嵌套0 · 函数 `math_hypot`

  ```c
   5949	    for (i = 0; i < argc; i++) {
   5950	        double x = js_to_number(js, args[i]);
   5951	        acc += x * x;
   5952	    }
  ```

- **L5975–5980** · `for` · 6 行 · 嵌套0 · 函数 `math_minmax`

  ```c
   5975	    for (i = 0; i < argc; i++) {
   5976	        double x = js_to_number(js, args[i]);
   5977	        if (x != x)
   5978	            return js_num(NAN);
   5979	        best = ud ? (x > best ? x : best) : (x < best ? x : best);
   5980	    }
  ```

- **L6038–6041** · `while` · 4 行 · 嵌套0 · 函数 `math_clz32`

  ```c
   6038	    while (!(x & 0x80000000u)) {
   6039	        x <<= 1;
   6040	        n++;
   6041	    }
  ```

- **L6175–6176** · `while` · 2 行 · 嵌套0 · 函数 `native_parse_int`

  ```c
   6175	    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
   6176	        p++;
  ```

- **L6189–6195** · `for` · 7 行 · 嵌套0 · 函数 `native_parse_int`

  ```c
   6189	    for (; *p; p++) {
   6190	        int d = radix_digit((unsigned char)*p);
   6191	        if (d < 0 || d >= radix)
   6192	            break;
   6193	        acc = acc * radix + d;
   6194	        any = 1;
   6195	    }
  ```

- **L6221–6222** · `while` · 2 行 · 嵌套0 · 函数 `native_parse_float`

  ```c
   6221	    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
   6222	        p++;
  ```

- **L6308–6313** · `for` · 6 行 · 嵌套0 · 函数 `native_encode_uri_component`

  ```c
   6308	    for (; *p; p++) {
   6309	        if (strchr(uri_unreserved, *p) || (ud && (strchr(";/?:@&=+$,#", *p) || *p == '!')))
   6310	            out[o++] = (char)*p;
   6311	        else
   6312	            o += (size_t)snprintf(out + o, cap - o, "%%%02X", *p);
   6313	    }
  ```

- **L6365–6375** · `for` · 11 行 · 嵌套0 · 函数 `native_decode_uri_component`

  ```c
   6365	    for (; *p; p++) {
   6366	        if (*p == '%' && p[1] && p[2]) {
   6367	            int h = uri_hex((unsigned char)p[1]), l = uri_hex((unsigned char)p[2]);
   6368	            if (h >= 0 && l >= 0) {
   6369	                out[o++] = (char)(h * 16 + l);
   6370	                p += 2;
   6371	                continue;
   6372	            }
   6373	        }
   6374	        out[o++] = *p;
   6375	    }
  ```

- **L6430–6443** · `for` · 14 行 · 嵌套0 · 函数 `native_escape`

  ```c
   6430	    for (; *p;) {
   6431	        uint32_t cp = 0;
   6432	        int n = hpe_utf8_next(p, &cp);
   6433	        p += n > 0 ? n : 1;
   6434	        if (cp < 128 && strchr(escape_unreserved, (int)cp)) {
   6435	            out[o++] = (char)cp;
   6436	        } else if (cp <= 0xFFFF) {
   6437	            escape_unit(out, &o, cp);
   6438	        } else {
   6439	            uint32_t v = cp - 0x10000u;
   6440	            escape_unit(out, &o, 0xD800u + (v >> 10));
   6441	            escape_unit(out, &o, 0xDC00u + (v & 0x3FFu));
   6442	        }
   6443	    }
  ```

- **L6464–6469** · `for` · 6 行 · 嵌套0 · 函数 `unescape_at`

  ```c
   6464	        for (i = 0; i < 4; i++) {
   6465	            int d = s[2 + i] ? uri_hex((unsigned char)s[2 + i]) : -1;
   6466	            if (d < 0)
   6467	                return -1;
   6468	            v = (v << 4) | (uint32_t)d;
   6469	        }
  ```

- **L6504–6523** · `while` · 20 行 · 嵌套0 · 函数 `native_unescape`

  ```c
   6504	    while (*p) {
   6505	        const char *save = p;
   6506	        int u = unescape_at(&p);
   6507	        uint32_t cp = 0;
   6508	        if (u < 0) {
   6509	            out[o++] = *save;
   6510	            p = save + 1;
   6511	            continue;
   6512	        }
   6513	        cp = (uint32_t)u;
   6514	        if (u >= 0xD800 && u <= 0xDBFF && p[0] == '%' && p[1] == 'u') {
   6515	            const char *next = p;
   6516	            int lo = unescape_at(&next);
   6517	            if (lo >= 0xDC00 && lo <= 0xDFFF) {
   6518	                cp = 0x10000u + (((uint32_t)u - 0xD800u) << 10) + ((uint32_t)lo - 0xDC00u);
   6519	                p = next;
   6520	            }
   6521	        }
   6522	        o += (size_t)hpe_utf8_encode(cp, out + o);
   6523	    }
  ```

- **L6602–6606** · `while` · 5 行 · 嵌套0 · 函数 `string_charCodeAt`

  ```c
   6602	    while (k < i && *p) {
   6603	        uint32_t cp = 0;
   6604	        p += hpe_utf8_next(p, &cp);
   6605	        k++;
   6606	    }
  ```

- **L6642–6646** · `while` · 5 行 · 嵌套0 · 函数 `string_indexOf`

  ```c
   6642	            while (k < from && *p) {
   6643	                uint32_t cp = 0;
   6644	                p += hpe_utf8_next(p, &cp);
   6645	                k++;
   6646	            }
  ```

- **L6681–6684** · `for` · 4 行 · 嵌套0 · 函数 `string_lastIndexOf`

  ```c
   6681	    for (i = sl - nl + 1; i-- > 0;) {
   6682	        if (!strncmp(s + i, needle, nl))
   6683	            return js_num((double)utf8_strlen_n(s, i));
   6684	    }
  ```

- **L6700–6704** · `while` · 5 行 · 嵌套0 · 函数 `utf8_offset`

  ```c
   6700	    while (k < i && *p) {
   6701	        uint32_t cp = 0;
   6702	        p += hpe_utf8_next(p, &cp);
   6703	        k++;
   6704	    }
  ```

- **L6830–6832** · `for` · 3 行 · 嵌套0 · 函数 `string_toUpperCase`

  ```c
   6830	    for (i = 0; out[i]; i++)
   6831	        if (out[i] >= 'a' && out[i] <= 'z')
   6832	            out[i] = (char)(out[i] - 'a' + 'A');
  ```

- **L6855–6857** · `for` · 3 行 · 嵌套0 · 函数 `string_toLowerCase`

  ```c
   6855	    for (i = 0; out[i]; i++)
   6856	        if (out[i] >= 'A' && out[i] <= 'Z')
   6857	            out[i] = (char)(out[i] - 'A' + 'a');
  ```

- **L6882–6884** · `for` · 3 行 · 嵌套0 · 函数 `string_toLocaleUpperCase`

  ```c
   6882	    for (i = 0; out[i]; i++)
   6883	        if (out[i] >= 'a' && out[i] <= 'z')
   6884	            out[i] = (char)(out[i] - 'a' + 'A');
  ```

- **L6907–6909** · `for` · 3 行 · 嵌套0 · 函数 `string_toLocaleLowerCase`

  ```c
   6907	    for (i = 0; out[i]; i++)
   6908	        if (out[i] >= 'A' && out[i] <= 'Z')
   6909	            out[i] = (char)(out[i] - 'A' + 'a');
  ```

- **L6931–6932** · `while` · 2 行 · 嵌套0 · 函数 `string_trim`

  ```c
   6931	    while (*b && (*b == ' ' || *b == '\t' || *b == '\n' || *b == '\r' || *b == '\f' || *b == '\v'))
   6932	        b++;
  ```

- **L6933–6935** · `while` · 3 行 · 嵌套0 · 函数 `string_trim`

  ```c
   6933	    while (e > b && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r' ||
   6934	                     e[-1] == '\f' || e[-1] == '\v'))
   6935	        e--;
  ```

- **L6968–6969** · `for` · 2 行 · 嵌套0 · 函数 `string_pad`

  ```c
   6968	        for (i = 0; o < fill * plen; i = (i + 1) % plen)
   6969	            out[o++] = pad[i];
  ```

- **L6974–6975** · `for` · 2 行 · 嵌套0 · 函数 `string_pad`

  ```c
   6974	        for (i = 0; o < fill * plen + (int)strlen(s); i = (i + 1) % plen)
   6975	            out[o++] = pad[i];
  ```

- **L7005–7006** · `for` · 2 行 · 嵌套0 · 函数 `string_repeat`

  ```c
   7005	    for (i = 0; i < n; i++)
   7006	        memcpy(out + (size_t)i * sl, s, sl);
  ```

- **L7029–7030** · `while` · 2 行 · 嵌套0 · 函数 `string_trim_side`

  ```c
   7029	        while (n > 0 && hpe_is_space(s[n - 1]))
   7030	            n--;
  ```

- **L7034–7035** · `while` · 2 行 · 嵌套0 · 函数 `string_trim_side`

  ```c
   7034	        while (s[i] && hpe_is_space(s[i]))
   7035	            i++;
  ```

- **L7062–7063** · `while` · 2 行 · 嵌套0 · 函数 `repl_grow`

  ```c
   7062	        while (ncap < o + need + 1)
   7063	            ncap *= 2;
  ```

- **L7117–7121** · `for` · 5 行 · 嵌套0 · 函数 `replaceall_empty`

  ```c
   7117	    for (p = s; *p; p++) {
   7118	        out[o++] = *p;
   7119	        memcpy(out + o, rs, rl);
   7120	        o += rl;
   7121	    }
  ```

- **L7144–7164** · `for` · 21 行 · 嵌套0 · 函数 `replaceall_plain` ⚠ 无界循环

  ```c
   7144	    for (;;) {
   7145	        const char *hit = strstr(p, n);
   7146	        char *rs = NULL;
   7147	        size_t seg = 0, rslen = 0;
   7148	
   7149	        if (!hit) {
   7150	            seg = strlen(p);
   7151	            memcpy(out + o, p, seg);
   7152	            o += seg;
   7153	            break;
   7154	        }
   7155	        out = repl_grow(js, out, o, &cap, (size_t)(hit - p));
   7156	        memcpy(out + o, p, (size_t)(hit - p));
   7157	        o += (size_t)(hit - p);
   7158	        rs = repl_value(js, rep, n, s, hit);
   7159	        rslen = strlen(rs);
   7160	        out = repl_grow(js, out, o, &cap, rslen);
   7161	        memcpy(out + o, rs, rslen);
   7162	        o += rslen;
   7163	        p = hit + nl;
   7164	    }
  ```

- **L7224–7225** · `while` · 2 行 · 嵌套0 · 函数 `string_codePointAt`

  ```c
   7224	    while (k < i && *p)
   7225	        p += hpe_utf8_next(p, &cp), k++;
  ```

- **L7282–7296** · `for` · 15 行 · 嵌套0 · 函数 `string_matchAll` ⚠ 无界循环

  ```c
   7282	        for (;;) {
   7283	            int caps[RE_CAPS] = {0};
   7284	            int m = 0, i = 0;
   7285	            for (i = 0; i < RE_CAPS; i++)
   7286	                caps[i] = -1;
   7287	            m = hpe_regex_search(re, s, off, caps, RE_CAPS);
   7288	            if (m < 0)
   7289	                break;
   7290	            if (caps[1] < 0)
   7291	                caps[1] = m;
   7292	            array_push_value(js, out, regex_make_result(js, re, s, caps, total, hpe_regex_flags(re)));
   7293	            off = caps[1] > caps[0] ? caps[1] : caps[0] + 1;
   7294	            if ((size_t)off > strlen(s))
   7295	                break;
   7296	        }
  ```

- **L7285–7286** · `for` · 2 行 · 嵌套1 · 函数 `string_matchAll`

  ```c
   7285	            for (i = 0; i < RE_CAPS; i++)
   7286	                caps[i] = -1;
  ```

- **L7377–7403** · `for` · 27 行 · 嵌套0 · 函数 `array_join_impl`

  ```c
   7377	    for (i = 0; i < len; i++) {
   7378	        JsValue e = array_get_index(js, src, i);
   7379	        char *s = NULL;
   7380	        size_t sl = 0;
   7381	        if (i)
   7382	            s = NULL;
   7383	        if (e.t != JS_UNDEF && e.t != JS_NULL)
   7384	            s = js_to_string(js, e);
   7385	        sl = s ? strlen(s) : 0;
   7386	        if (o + sl + sepl + 2 > cap) {
   7387	            while (o + sl + sepl + 2 > cap)
   7388	                cap *= 2;
   7389	            {
   7390	                char *nb = (char *)hpe_js_alloc(js, cap);
   7391	                memcpy(nb, out, o);
   7392	                out = nb;
   7393	            }
   7394	        }
   7395	        if (i && sepl) {
   7396	            memcpy(out + o, sep, sepl);
   7397	            o += sepl;
   7398	        }
   7399	        if (sl) {
   7400	            memcpy(out + o, s, sl);
   7401	            o += sl;
   7402	        }
   7403	    }
  ```

- **L7387–7388** · `while` · 2 行 · 嵌套1 · 函数 `array_join_impl`

  ```c
   7387	            while (o + sl + sepl + 2 > cap)
   7388	                cap *= 2;
  ```

- **L7448–7449** · `for` · 2 行 · 嵌套0 · 函数 `array_push`

  ```c
   7448	    for (i = 0; i < argc; i++)
   7449	        array_push_value(js, src, a[i]);
  ```

- **L7512–7513** · `for` · 2 行 · 嵌套0 · 函数 `array_shift`

  ```c
   7512	    for (i = 1; i < len; i++)
   7513	        array_set_index(js, src, i - 1, array_get_index(js, src, i));
  ```

- **L7542–7543** · `for` · 2 行 · 嵌套0 · 函数 `array_unshift`

  ```c
   7542	    for (i = len - 1; i >= 0; i--)
   7543	        array_set_index(js, src, i + argc, array_get_index(js, src, i));
  ```

- **L7544–7545** · `for` · 2 行 · 嵌套0 · 函数 `array_unshift`

  ```c
   7544	    for (i = 0; i < argc; i++)
   7545	        array_set_index(js, src, i, a[i]);
  ```

- **L7579–7580** · `for` · 2 行 · 嵌套0 · 函数 `array_slice`

  ```c
   7579	    for (i = start; i < end; i++)
   7580	        array_push_value(js, out, array_get_index(js, src, i));
  ```

- **L7620–7621** · `for` · 2 行 · 嵌套0 · 函数 `array_splice`

  ```c
   7620	    for (i = 0; i < del; i++)
   7621	        array_push_value(js, removed, array_get_index(js, src, start + i));
  ```

- **L7624–7625** · `for` · 2 行 · 嵌套0 · 函数 `array_splice`

  ```c
   7624	    for (i = 0; i < tailn; i++)
   7625	        tail[i] = array_get_index(js, src, start + del + i);
  ```

- **L7627–7628** · `for` · 2 行 · 嵌套0 · 函数 `array_splice`

  ```c
   7627	    for (i = 2; i < argc; i++)
   7628	        array_push_value(js, src, a[i]);
  ```

- **L7629–7630** · `for` · 2 行 · 嵌套0 · 函数 `array_splice`

  ```c
   7629	    for (i = 0; i < tailn; i++)
   7630	        array_push_value(js, src, tail[i]);
  ```

- **L7655–7656** · `for` · 2 行 · 嵌套0 · 函数 `array_concat`

  ```c
   7655	        for (k = 0; k < len; k++)
   7656	            array_push_value(js, out, array_get_index(js, src, k));
  ```

- **L7658–7673** · `for` · 16 行 · 嵌套0 · 函数 `array_concat`

  ```c
   7658	    for (i = 0; i < argc; i++) {
   7659	        int spread = a[i].t == JS_OBJ && a[i].obj && a[i].obj->kind == JS_OBJ_ARRAY;
   7660	        if (spread) {
   7661	            /* Symbol.isConcatSpreadable === false keeps the array whole */
   7662	            JsValue ics = js_obj_get(js, a[i].obj, "Symbol.isConcatSpreadable");
   7663	            if (ics.t != JS_UNDEF && !js_truthy(ics))
   7664	                spread = 0;
   7665	        }
   7666	        if (spread) {
   7667	            int len = array_length(js, a[i].obj), k;
   7668	            for (k = 0; k < len; k++)
   7669	                array_push_value(js, out, array_get_index(js, a[i].obj, k));
   7670	        } else {
   7671	            array_push_value(js, out, a[i]);
   7672	        }
   7673	    }
  ```

- **L7668–7669** · `for` · 2 行 · 嵌套1 · 函数 `array_concat`

  ```c
   7668	            for (k = 0; k < len; k++)
   7669	                array_push_value(js, out, array_get_index(js, a[i].obj, k));
  ```

- **L7701–7703** · `for` · 3 行 · 嵌套0 · 函数 `array_indexOf`

  ```c
   7701	    for (i = from; i < len; i++)
   7702	        if (js_values_equal(js, array_get_index(js, src, i), needle, 1))
   7703	            return js_num((double)i);
  ```

- **L7732–7734** · `for` · 3 行 · 嵌套0 · 函数 `array_lastIndexOf`

  ```c
   7732	    for (i = from; i >= 0; i--)
   7733	        if (js_values_equal(js, array_get_index(js, src, i), needle, 1))
   7734	            return js_num((double)i);
  ```

- **L7760–7764** · `for` · 5 行 · 嵌套0 · 函数 `array_includes`

  ```c
   7760	    for (i = 0; i < len; i++) {
   7761	        JsValue e = array_get_index(js, src, i);
   7762	        if (js_values_equal(js, e, needle, 1) || (e.t == JS_NUM && needle.t == JS_NUM && e.num != e.num && needle.num != needle.num))
   7763	            return js_bool(1);
   7764	    }
  ```

- **L7798–7824** · `for` · 27 行 · 嵌套0 · 函数 `arr_iterate`

  ```c
   7798	    for (i = 0; i < len; i++) {
   7799	        JsValue v = array_get_index(js, src, i);
   7800	        JsValue args[3] = {0};
   7801	        JsValue r = {0};
   7802	        args[0] = v;
   7803	        args[1] = js_num((double)i);
   7804	        args[2] = js_objval(src);
   7805	        r = call_value(js, NULL, cb, this_arg, args, 3, 0);
   7806	        if (mode == ARR_MAP) {
   7807	            array_push_value(js, out, r);
   7808	        } else if (mode == ARR_FILTER) {
   7809	            if (js_truthy(r))
   7810	                array_push_value(js, out, v);
   7811	        } else if (mode == ARR_SOME) {
   7812	            if (js_truthy(r))
   7813	                return js_bool(1);
   7814	        } else if (mode == ARR_EVERY) {
   7815	            if (!js_truthy(r))
   7816	                return js_bool(0);
   7817	        } else if (mode == ARR_FIND) {
   7818	            if (js_truthy(r))
   7819	                return v;
   7820	        } else if (mode == ARR_FINDIDX) {
   7821	            if (js_truthy(r))
   7822	                return js_num((double)i);
   7823	        }
   7824	    }
  ```

- **L8009–8010** · `while` · 2 行 · 嵌套0 · 函数 `array_reduce`

  ```c
   8009	        while (i < len && array_get_index(js, src, i).t == JS_UNDEF)
   8010	            i++;
  ```

- **L8015–8022** · `for` · 8 行 · 嵌套0 · 函数 `array_reduce`

  ```c
   8015	    for (; i < len; i++) {
   8016	        JsValue args[4] = {0};
   8017	        args[0] = acc;
   8018	        args[1] = array_get_index(js, src, i);
   8019	        args[2] = js_num((double)i);
   8020	        args[3] = js_objval(src);
   8021	        acc = call_value(js, NULL, a[0], js_undef(), args, 4, 0);
   8022	    }
  ```

- **L8052–8053** · `while` · 2 行 · 嵌套0 · 函数 `array_reduceRight`

  ```c
   8052	        while (i >= 0 && array_get_index(js, src, i).t == JS_UNDEF)
   8053	            i--;
  ```

- **L8058–8065** · `for` · 8 行 · 嵌套0 · 函数 `array_reduceRight`

  ```c
   8058	    for (; i >= 0; i--) {
   8059	        JsValue args[4] = {0};
   8060	        args[0] = acc;
   8061	        args[1] = array_get_index(js, src, i);
   8062	        args[2] = js_num((double)i);
   8063	        args[3] = js_objval(src);
   8064	        acc = call_value(js, NULL, a[0], js_undef(), args, 4, 0);
   8065	    }
  ```

- **L8088–8096** · `for` · 9 行 · 嵌套0 · 函数 `array_find_last`

  ```c
   8088	    for (i = len - 1; i >= 0; i--) {
   8089	        JsValue v = array_get_index(js, src, i);
   8090	        JsValue args[3] = {0};
   8091	        args[0] = v;
   8092	        args[1] = js_num((double)i);
   8093	        args[2] = js_objval(src);
   8094	        if (js_truthy(call_value(js, NULL, cb, js_undef(), args, 3, 0)))
   8095	            return ud ? v : js_num((double)i);
   8096	    }
  ```

- **L8143–8144** · `for` · 2 行 · 嵌套0 · 函数 `array_copyWithin`

  ```c
   8143	        for (i = count - 1; i >= 0; i--) /* copy backwards to avoid clobbering */
   8144	            array_set_index(js, src, to + i, array_get_index(js, src, from + i));
  ```

- **L8146–8147** · `for` · 2 行 · 嵌套0 · 函数 `array_copyWithin`

  ```c
   8146	        for (i = 0; i < count; i++)
   8147	            array_set_index(js, src, to + i, array_get_index(js, src, from + i));
  ```

- **L8174–8179** · `for` · 6 行 · 嵌套0 · 函数 `array_entries`

  ```c
   8174	    for (i = 0; i < len; i++) {
   8175	        JsValue pair[2] = {0};
   8176	        pair[0] = js_num((double)i);
   8177	        pair[1] = array_get_index(js, src, i);
   8178	        array_push_value(js, items, array_of(js, pair, 2));
   8179	    }
  ```

- **L8227–8231** · `for` · 5 行 · 嵌套0 · 函数 `array_reverse`

  ```c
   8227	    for (i = 0; i < len / 2; i++) {
   8228	        JsValue t = array_get_index(js, src, i);
   8229	        array_set_index(js, src, i, array_get_index(js, src, len - 1 - i));
   8230	        array_set_index(js, src, len - 1 - i, t);
   8231	    }
  ```

- **L8289–8316** · `for` · 28 行 · 嵌套0 · 函数 `array_sort`

  ```c
   8289	    for (i = 0; i < len; i++) { /* insertion sort: stable + tiny code */
   8290	        for (j = i; j > 0; j--) {
   8291	            JsValue x = array_get_index(js, src, j - 1);
   8292	            JsValue y = array_get_index(js, src, j);
   8293	            int c = 0;
   8294	            if (has_cmp) {
   8295	                JsValue args[2] = {0};
   8296	                double d = 0;
   8297	                args[0] = x;
   8298	                args[1] = y;
   8299	                /* the comparator may legitimately return NaN; test before the
   8300	                 * narrowing cast, since (int)NaN is undefined behaviour */
   8301	                d = js_to_number(js, call_value(js, NULL, cmp, js_undef(), args, 2, 0));
   8302	                c = (d != d) ? 0 : (int)d;
   8303	            } else {
   8304	                int undef = 0;
   8305	                c = default_cmp(js, x, y, &undef);
   8306	                if (undef)
   8307	                    c = (x.t == JS_UNDEF) ? 1 : -1;
   8308	            }
   8309	            if (c > 0) {
   8310	                array_set_index(js, src, j - 1, y);
   8311	                array_set_index(js, src, j, x);
   8312	            } else {
   8313	                break;
   8314	            }
   8315	        }
   8316	    }
  ```

- **L8290–8315** · `for` · 26 行 · 嵌套1 · 函数 `array_sort`

  ```c
   8290	        for (j = i; j > 0; j--) {
   8291	            JsValue x = array_get_index(js, src, j - 1);
   8292	            JsValue y = array_get_index(js, src, j);
   8293	            int c = 0;
   8294	            if (has_cmp) {
   8295	                JsValue args[2] = {0};
   8296	                double d = 0;
   8297	                args[0] = x;
   8298	                args[1] = y;
   8299	                /* the comparator may legitimately return NaN; test before the
   8300	                 * narrowing cast, since (int)NaN is undefined behaviour */
   8301	                d = js_to_number(js, call_value(js, NULL, cmp, js_undef(), args, 2, 0));
   8302	                c = (d != d) ? 0 : (int)d;
   8303	            } else {
   8304	                int undef = 0;
   8305	                c = default_cmp(js, x, y, &undef);
   8306	                if (undef)
   8307	                    c = (x.t == JS_UNDEF) ? 1 : -1;
   8308	            }
   8309	            if (c > 0) {
   8310	                array_set_index(js, src, j - 1, y);
   8311	                array_set_index(js, src, j, x);
   8312	            } else {
   8313	                break;
   8314	            }
   8315	        }
  ```

- **L8333–8339** · `for` · 7 行 · 嵌套0 · 函数 `flat_into`

  ```c
   8333	    for (i = 0; i < len; i++) {
   8334	        JsValue v = array_get_index(js, src, i);
   8335	        if (depth > 0 && v.t == JS_OBJ && v.obj && v.obj->kind == JS_OBJ_ARRAY)
   8336	            flat_into(js, out, v.obj, depth - 1);
   8337	        else
   8338	            array_push_value(js, out, v);
   8339	    }
  ```

- **L8457–8458** · `for` · 2 行 · 嵌套0 · 函数 `array_fill`

  ```c
   8457	    for (i = start; i < end; i++)
   8458	        array_set_index(js, src, i, v);
  ```

- **L8484–8485** · `for` · 2 行 · 嵌套0 · 函数 `array_keys`

  ```c
   8484	    for (i = 0; i < len; i++)
   8485	        array_push_value(js, out, js_num((double)i));
  ```

- **L8511–8512** · `for` · 2 行 · 嵌套0 · 函数 `array_values`

  ```c
   8511	    for (i = 0; i < len; i++)
   8512	        array_push_value(js, out, array_get_index(js, src, i));
  ```

- **L8544–8553** · `for` · 10 行 · 嵌套0 · 函数 `native_array_from`

  ```c
   8544	    for (i = 0; i < n; i++) {
   8545	        JsValue v = js_iter_at(js, src, i);
   8546	        if (js_is_callable(fn)) {
   8547	            JsValue args[2] = {0};
   8548	            args[0] = v;
   8549	            args[1] = js_num((double)i);
   8550	            v = call_value(js, NULL, fn, js_undef(), args, 2, 0);
   8551	        }
   8552	        array_push_value(js, out, v);
   8553	    }
  ```

- **L8648–8649** · `for` · 2 行 · 嵌套0 · 函数 `object_values`

  ```c
   8648	        for (i = 0; i < nk; i++)
   8649	            array_push_value(js, out, member_get(js, NULL, v, keys[i], 0));
  ```

- **L8676–8681** · `for` · 6 行 · 嵌套0 · 函数 `object_entries`

  ```c
   8676	        for (i = 0; i < nk; i++) {
   8677	            JsValue pair[2] = {0};
   8678	            pair[0] = js_string(js, keys[i]);
   8679	            pair[1] = member_get(js, NULL, v, keys[i], 0);
   8680	            array_push_value(js, out, array_of(js, pair, 2));
   8681	        }
  ```

- **L8708–8720** · `for` · 13 行 · 嵌套0 · 函数 `object_assign`

  ```c
   8708	    for (i = 1; i < argc; i++) {
   8709	        JsValue src = a[i];
   8710	        if (src.t != JS_OBJ || !src.obj)
   8711	            continue;
   8712	        {
   8713	            char **keys;
   8714	            int nk, k;
   8715	            js_obj_own_keys(src.obj, &keys, &nk);
   8716	            for (k = 0; k < nk; k++)
   8717	                member_set(js, NULL, target, keys[k], member_get(js, NULL, src, keys[k], 0), 0);
   8718	            free(keys);
   8719	        }
   8720	    }
  ```

- **L8716–8717** · `for` · 2 行 · 嵌套1 · 函数 `object_assign`

  ```c
   8716	            for (k = 0; k < nk; k++)
   8717	                member_set(js, NULL, target, keys[k], member_get(js, NULL, src, keys[k], 0), 0);
  ```

- **L8996–9001** · `for` · 6 行 · 嵌套0 · 函数 `object_from_entries`

  ```c
   8996	    for (i = 0; i < n; i++) {
   8997	        JsValue entry = js_iter_at(js, src, i);
   8998	        JsValue k = js_iter_at(js, entry, 0);
   8999	        JsValue v = js_iter_at(js, entry, 1);
   9000	        js_obj_set(js, out, js_to_string(js, k), v);
   9001	    }
  ```

- **L9029–9033** · `for` · 5 行 · 嵌套0 · 函数 `object_get_own_property_names`

  ```c
   9029	            for (i = 0; i < len; i++) {
   9030	                char buf[24] = {0};
   9031	                snprintf(buf, sizeof(buf), "%d", i);
   9032	                array_push_value(js, out, js_string(js, buf));
   9033	            }
  ```

- **L9035–9036** · `for` · 2 行 · 嵌套0 · 函数 `object_get_own_property_names`

  ```c
   9035	        for (i = 0; i < v.obj->prop_count; i++)
   9036	            array_push_value(js, out, js_string(js, v.obj->props[i].key));
  ```

- **L9163–9166** · `while` · 4 行 · 嵌套0 · 函数 `number_this_toString`

  ```c
   9163	        while (u) {
   9164	            buf[o++] = digits[u % (unsigned)radix];
   9165	            u /= (unsigned)radix;
   9166	        }
  ```

- **L9171–9175** · `for` · 5 行 · 嵌套0 · 函数 `number_this_toString`

  ```c
   9171	            for (i = 0; i < o / 2; i++) {
   9172	                char t = buf[i];
   9173	                buf[i] = buf[o - 1 - i];
   9174	                buf[o - 1 - i] = t;
   9175	            }
  ```

- **L9463–9464** · `while` · 2 行 · 嵌套0 · 函数 `jsbuf_add`

  ```c
   9463	        while (b->len + n + 1 > b->cap)
   9464	            b->cap *= 2;
  ```

- **L9497–9529** · `for` · 33 行 · 嵌套0 · 函数 `json_quote` ⚠ 长体33行

  ```c
   9497	    for (; *p; p++) {
   9498	        switch (*p) {
   9499	        case '"':
   9500	            jsbuf_add(b, "\\\"", 2);
   9501	            break;
   9502	        case '\\':
   9503	            jsbuf_add(b, "\\\\", 2);
   9504	            break;
   9505	        case '\n':
   9506	            jsbuf_add(b, "\\n", 2);
   9507	            break;
   9508	        case '\r':
   9509	            jsbuf_add(b, "\\r", 2);
   9510	            break;
   9511	        case '\t':
   9512	            jsbuf_add(b, "\\t", 2);
   9513	            break;
   9514	        case '\b':
   9515	            jsbuf_add(b, "\\b", 2);
   9516	            break;
   9517	        case '\f':
   9518	            jsbuf_add(b, "\\f", 2);
   9519	            break;
   9520	        default:
   9521	            if (*p < 0x20) {
   9522	                char tmp[8] = {0};
   9523	                snprintf(tmp, sizeof(tmp), "\\u%04x", *p);
   9524	                jsbuf_add(b, tmp, 6);
   9525	            } else {
   9526	                jsbuf_add(b, (const char *)p, 1);
   9527	            }
   9528	        }
   9529	    }
  ```

- **L9566–9570** · `for` · 5 行 · 嵌套0 · 函数 `json_write_array`

  ```c
   9566	    for (i = 0; i < len; i++) {
   9567	        if (i)
   9568	            jsbuf_add(b, ",", 1);
   9569	        json_write(js, b, array_get_index(js, o, i), depth + 1);
   9570	    }
  ```

- **L9592–9603** · `for` · 12 行 · 嵌套0 · 函数 `json_write_object`

  ```c
   9592	    for (i = 0; i < nk; i++) {
   9593	        JsValue pv = member_get(js, NULL, v, keys[i], 0);
   9594	
   9595	        if (pv.t == JS_UNDEF || json_is_function(pv))
   9596	            continue;
   9597	        if (!first)
   9598	            jsbuf_add(b, ",", 1);
   9599	        first = 0;
   9600	        json_quote(b, keys[i]);
   9601	        jsbuf_add(b, ":", 1);
   9602	        json_write(js, b, pv, depth + 1);
   9603	    }
  ```

- **L9773–9774** · `while` · 2 行 · 嵌套0 · 函数 `json_ws`

  ```c
   9773	    while (*j->p == ' ' || *j->p == '\t' || *j->p == '\n' || *j->p == '\r')
   9774	        j->p++;
  ```

- **L9811–9816** · `for` · 6 行 · 嵌套0 · 函数 `json_str_unicode`

  ```c
   9811	    for (k = 0; k < 4 && *j->p; k++, j->p++) {
   9812	        int d = uri_hex((unsigned char)*j->p);
   9813	        if (d < 0)
   9814	            break;
   9815	        v = v * 16 + (unsigned)d;
   9816	    }
  ```

- **L9865–9878** · `while` · 14 行 · 嵌套0 · 函数 `json_parse_string`

  ```c
   9865	    while (*j->p && *j->p != '"') {
   9866	        char c = *j->p++;
   9867	        if (c == '\\' && *j->p) {
   9868	            char e = *j->p++;
   9869	            if (e == 'u') {
   9870	                json_str_unicode(j, &buf, &cap, &n);
   9871	                continue;
   9872	            }
   9873	            c = json_escape_simple(e, c);
   9874	        }
   9875	        if (n + 2 > cap)
   9876	            json_str_grow(j, &buf, &cap, n);
   9877	        buf[n++] = c;
   9878	    }
  ```

- **L9903–9914** · `for` · 12 行 · 嵌套0 · 函数 `json_parse_array` ⚠ 无界循环

  ```c
   9903	    for (;;) {
   9904	        array_push_value(j->js, arr, json_parse_value(j));
   9905	        json_ws(j);
   9906	        if (*j->p == ',') {
   9907	            j->p++;
   9908	            json_ws(j);
   9909	            continue;
   9910	        }
   9911	        if (*j->p == ']')
   9912	            j->p++;
   9913	        break;
   9914	    }
  ```

- **L9936–9957** · `for` · 22 行 · 嵌套0 · 函数 `json_parse_object` ⚠ 无界循环

  ```c
   9936	    for (;;) {
   9937	        JsValue key = {0};
   9938	        JsValue v = {0};
   9939	        json_ws(j);
   9940	        if (*j->p != '"')
   9941	            js_error(j->js, 0, "JSON.parse: expected a property name");
   9942	        key = json_parse_string(j);
   9943	        json_ws(j);
   9944	        if (*j->p == ':')
   9945	            j->p++;
   9946	        json_ws(j);
   9947	        v = json_parse_value(j);
   9948	        js_obj_set(j->js, o, key.str, v);
   9949	        json_ws(j);
   9950	        if (*j->p == ',') {
   9951	            j->p++;
   9952	            continue;
   9953	        }
   9954	        if (*j->p == '}')
   9955	            j->p++;
   9956	        break;
   9957	    }
  ```

- **L10073–10075** · `for` · 3 行 · 嵌套0 · 函数 `regex_is_global`

  ```c
  10073	    for (s = fl.str; *s; s++)
  10074	        if (*s == 'g')
  10075	            return 1;
  ```

- **L10097–10099** · `for` · 3 行 · 嵌套0 · 函数 `regex_uses_last_index`

  ```c
  10097	    for (s = fl.str; *s; s++)
  10098	        if (*s == 'g' || *s == 'y')
  10099	            return 1;
  ```

- **L10164–10171** · `for` · 8 行 · 嵌套0 · 函数 `regex_make_result`

  ```c
  10164	    for (g = 0; g < total; g++) {
  10165	        int bi = 2 + g * 2, ei = bi + 1;
  10166	        if (bi >= RE_CAPS || caps[bi] < 0 || caps[ei] < caps[bi])
  10167	            array_push_value(js, out, js_undef());
  10168	        else
  10169	            array_push_value(js, out,
  10170	                             js_string_len(js, s + caps[bi], (size_t)(caps[ei] - caps[bi])));
  10171	    }
  ```

- **L10220–10234** · `for` · 15 行 · 嵌套0 · 函数 `regex_make_indices`

  ```c
  10220	    for (g = 1; g <= total; g++) {
  10221	        int bi = 2 + (g - 1) * 2, ei = bi + 1;
  10222	        const char *name = hpe_regex_group_name(re, g);
  10223	        JsValue pair = {0};
  10224	        if (bi >= RE_CAPS || caps[bi] < 0 || caps[ei] < caps[bi])
  10225	            pair = js_undef();
  10226	        else
  10227	            pair = regex_index_pair(js, caps[bi], caps[ei]);
  10228	        array_push_value(js, arr, pair);
  10229	        if (name) {
  10230	            if (!groups)
  10231	                groups = js_object_new(js);
  10232	            js_obj_set(js, groups, name, pair);
  10233	        }
  10234	    }
  ```

- **L10256–10270** · `for` · 15 行 · 嵌套0 · 函数 `regex_make_groups`

  ```c
  10256	    for (g = 1; g <= total; g++) {
  10257	        const char *name = hpe_regex_group_name(re, g);
  10258	        int bi = 0, ei = 0;
  10259	        if (!name)
  10260	            continue;
  10261	        if (!groups)
  10262	            groups = js_object_new(js);
  10263	        bi = 2 + (g - 1) * 2;
  10264	        ei = bi + 1;
  10265	        if (bi < RE_CAPS && caps[bi] >= 0 && caps[ei] >= caps[bi])
  10266	            js_obj_set(js, groups, name,
  10267	                       js_string_len(js, s + caps[bi], (size_t)(caps[ei] - caps[bi])));
  10268	        else
  10269	            js_obj_set(js, groups, name, js_undef());
  10270	    }
  ```

- **L10412–10443** · `while` · 32 行 · 嵌套0 · 函数 `repl_expand` ⚠ 长体32行

  ```c
  10412	    while (*p) {
  10413	        if (*p != '$') {
  10414	            jsbuf_add(b, p, 1);
  10415	            p++;
  10416	            continue;
  10417	        }
  10418	        p++;
  10419	        if (*p == '$') {
  10420	            jsbuf_add(b, "$", 1);
  10421	            p++;
  10422	        } else if (*p == '&') {
  10423	            int e = caps[1] < 0 ? caps[0] : caps[1];
  10424	            jsbuf_add(b, s + caps[0], (size_t)(e - caps[0]));
  10425	            p++;
  10426	        } else if (*p == '`') {
  10427	            jsbuf_add(b, s, (size_t)caps[0]);
  10428	            p++;
  10429	        } else if (*p == '\'') {
  10430	            int e = caps[1] < 0 ? caps[0] : caps[1];
  10431	            if ((size_t)e < sl)
  10432	                jsbuf_add(b, s + e, sl - (size_t)e);
  10433	            p++;
  10434	        } else if (*p >= '1' && *p <= '9') {
  10435	            int g = *p - '0';
  10436	            int bi = g * 2; /* group g -> caps[2g]/caps[2g+1] */
  10437	            if (g <= total && bi + 1 < RE_CAPS && caps[bi] >= 0 && caps[bi + 1] >= caps[bi])
  10438	                jsbuf_add(b, s + caps[bi], (size_t)(caps[bi + 1] - caps[bi]));
  10439	            p++;
  10440	        } else {
  10441	            jsbuf_add(b, "$", 1);
  10442	        }
  10443	    }
  ```

- **L10463–10469** · `for` · 7 行 · 嵌套0 · 函数 `repl_call_args`

  ```c
  10463	    for (i = 0; i < total; i++) {
  10464	        int bi = 2 + i * 2, ei = bi + 1;
  10465	
  10466	        args[i + 1] = (bi + 1 < RE_CAPS && caps[bi] >= 0 && caps[ei] >= caps[bi])
  10467	                          ? js_string_len(js, s + caps[bi], (size_t)(caps[ei] - caps[bi]))
  10468	                          : js_undef();
  10469	    }
  ```

- **L10531–10558** · `for` · 28 行 · 嵌套0 · 函数 `string_replace_regex` ⚠ 无界循环

  ```c
  10531	    for (;;) {
  10532	        int caps[RE_CAPS] = {0};
  10533	        int m = 0, i = 0;
  10534	
  10535	        for (i = 0; i < RE_CAPS; i++)
  10536	            caps[i] = -1;
  10537	        m = hpe_regex_search(re, s, off, caps, RE_CAPS);
  10538	        if (m < 0) {
  10539	            jsbuf_add(&b, s + off, strlen(s + off));
  10540	            break;
  10541	        }
  10542	        if (caps[1] < 0)
  10543	            caps[1] = m; /* empty match: use the search start as the end */
  10544	        jsbuf_add(&b, s + off, (size_t)(caps[0] - off));
  10545	        repl_append_match(js, &b, rep, rep_s, s, caps, total);
  10546	        /* advance past the match; an empty match advances one character to make
  10547	         * progress without looping forever */
  10548	        if (caps[1] > caps[0]) {
  10549	            off = caps[1];
  10550	        } else if ((size_t)off < strlen(s)) {
  10551	            jsbuf_add(&b, s + off, 1);
  10552	            off++;
  10553	        } else {
  10554	            break;
  10555	        }
  10556	        if (!global)
  10557	            break;
  10558	    }
  ```

- **L10535–10536** · `for` · 2 行 · 嵌套1 · 函数 `string_replace_regex`

  ```c
  10535	        for (i = 0; i < RE_CAPS; i++)
  10536	            caps[i] = -1;
  ```

- **L10693–10709** · `for` · 17 行 · 嵌套0 · 函数 `match_regex_global` ⚠ 无界循环

  ```c
  10693	    for (;;) {
  10694	        int caps[RE_CAPS] = {0};
  10695	        int m = 0, i = 0;
  10696	        for (i = 0; i < RE_CAPS; i++)
  10697	            caps[i] = -1;
  10698	        m = hpe_regex_search(re, s, off, caps, RE_CAPS);
  10699	        if (m < 0)
  10700	            break;
  10701	        if (caps[1] < 0)
  10702	            caps[1] = m;
  10703	        array_push_value(js, out,
  10704	                         js_string_len(js, s + caps[0], (size_t)(caps[1] - caps[0])));
  10705	        any = 1;
  10706	        off = caps[1] > caps[0] ? caps[1] : caps[0] + 1;
  10707	        if ((size_t)off > strlen(s))
  10708	            break;
  10709	    }
  ```

- **L10696–10697** · `for` · 2 行 · 嵌套1 · 函数 `match_regex_global`

  ```c
  10696	        for (i = 0; i < RE_CAPS; i++)
  10697	            caps[i] = -1;
  ```

- **L10729–10730** · `for` · 2 行 · 嵌套0 · 函数 `match_regex_once`

  ```c
  10729	    for (i = 0; i < RE_CAPS; i++)
  10730	        caps[i] = -1;
  ```

- **L10869–10875** · `for` · 7 行 · 嵌套0 · 函数 `native_map_ctor`

  ```c
  10869	        for (i = 0; i < n; i++) {
  10870	            JsValue pair = js_iter_at(js, a[0], i);
  10871	            JsValue kv[2] = {0};
  10872	            kv[0] = js_iter_at(js, pair, 0);
  10873	            kv[1] = js_iter_at(js, pair, 1);
  10874	            map_set_impl(js, js_objval(o), kv, 2, NULL);
  10875	        }
  ```

- **L10900–10902** · `for` · 3 行 · 嵌套0 · 函数 `map_locate`

  ```c
  10900	    for (i = 0; i < len; i++)
  10901	        if (js_values_equal(js, array_get_index(js, keys, i), key, 1))
  10902	            return js_num((double)i);
  ```

- **L11022–11023** · `for` · 2 行 · 嵌套0 · 函数 `map_delete`

  ```c
  11022	            for (k = i; k < n - 1; k++)
  11023	                array_set_index(js, o->payload_obj, k, array_get_index(js, o->payload_obj, k + 1));
  ```

- **L11025–11030** · `for` · 6 行 · 嵌套0 · 函数 `map_delete`

  ```c
  11025	            for (k = i; k < n - 1; k++) {
  11026	                char vb[24] = {0}, nb[24] = {0};
  11027	                snprintf(vb, sizeof(vb), "v%d", k);
  11028	                snprintf(nb, sizeof(nb), "v%d", k + 1);
  11029	                js_obj_set(js, o, vb, member_get(js, NULL, thisv, nb, 0));
  11030	            }
  ```

- **L11087–11094** · `for` · 8 行 · 嵌套0 · 函数 `map_forEach`

  ```c
  11087	    for (i = 0; i < n; i++) {
  11088	        JsValue args[3] = {0};
  11089	        char buf[24] = {0};
  11090	        args[0] = member_get(js, NULL, thisv, (snprintf(buf, sizeof(buf), "v%d", i), buf), 0);
  11091	        args[1] = array_get_index(js, o->payload_obj, i);
  11092	        args[2] = thisv;
  11093	        call_value(js, NULL, cb, js_undef(), args, 3, 0);
  11094	    }
  ```

- **L11450–11451** · `for` · 2 行 · 嵌套0 · 函数 `promise_static_all`

  ```c
  11450	    for (i = 0; i < n; i++)
  11451	        array_push_value(js, results, js_undef());
  ```

- **L11458–11471** · `for` · 14 行 · 嵌套0 · 函数 `promise_static_all`

  ```c
  11458	    for (i = 0; i < n; i++) {
  11459	        JsValue it = js_iter_at(js, arg_at(a, argc, 0), i);
  11460	        JsValue settled = promise_static_resolve(js, js_undef(), &it, 1, NULL);
  11461	        AllCtx *ctx = NULL;
  11462	        if (settled.t != JS_OBJ || !settled.obj)
  11463	            continue;
  11464	        ctx = (AllCtx *)hpe_js_alloc(js, sizeof(AllCtx));
  11465	        ctx->results = results;
  11466	        ctx->out = out;
  11467	        ctx->index = i;
  11468	        ctx->pending = pending;
  11469	        reaction_push(js, settled.obj, mk_native(js, all_hook_ok, ctx),
  11470	                      mk_native(js, all_hook_err, ctx), NULL);
  11471	    }
  ```

- **L11496–11507** · `for` · 12 行 · 嵌套0 · 函数 `promise_static_race`

  ```c
  11496	    for (i = 0; i < n; i++) {
  11497	        JsValue it = js_iter_at(js, arg_at(a, argc, 0), i);
  11498	        JsValue settled = promise_static_resolve(js, js_undef(), &it, 1, NULL);
  11499	        PromiseHooks *h = NULL;
  11500	        if (settled.t != JS_OBJ || !settled.obj)
  11501	            continue;
  11502	        h = (PromiseHooks *)hpe_js_alloc(js, sizeof(PromiseHooks));
  11503	        h->promise = out;
  11504	        h->settled = 0;
  11505	        reaction_push(js, settled.obj, mk_native(js, promise_hook_resolve, h),
  11506	                      mk_native(js, promise_hook_reject, h), NULL);
  11507	    }
  ```

- **L11559–11560** · `for` · 2 行 · 嵌套0 · 函数 `function_apply`

  ```c
  11559	        for (i = 0; i < n; i++)
  11560	            args[i] = js_iter_at(js, arr, i);
  ```

- **L11600–11601** · `for` · 2 行 · 嵌套0 · 函数 `function_bind`

  ```c
  11600	    for (i = 0; i < n; i++)
  11601	        bound->bound_args[i] = a[i + 1];
  ```

- **L11654–11660** · `for` · 7 行 · 嵌套0 · 函数 `function_ctor`

  ```c
  11654	    for (i = 0; i < argc - 1; i++) {
  11655	        const char *p = NULL;
  11656	        if (i)
  11657	            jsbuf_add(&src, ",", 1);
  11658	        p = js_to_string(js, a[i]);
  11659	        jsbuf_add(&src, p, strlen(p));
  11660	    }
  ```

- **L11734–11739** · `for` · 6 行 · 嵌套0 · 函数 `string_from_char_code`

  ```c
  11734	    for (i = 0; i < argc; i++) {
  11735	        char enc[4] = {0};
  11736	        uint32_t cp = (uint32_t)((long long)js_to_number(js, a[i]) & 0xFFFF);
  11737	        int n = hpe_utf8_encode(cp, enc);
  11738	        jsbuf_add(&b, enc, (size_t)n);
  11739	    }
  ```

- **L11767–11775** · `for` · 9 行 · 嵌套0 · 函数 `string_from_code_point`

  ```c
  11767	    for (i = 0; i < argc; i++) {
  11768	        char enc[4] = {0};
  11769	        double d = js_to_number(js, a[i]);
  11770	        int n = 0;
  11771	        if (d != d || d < 0 || d > 0x10FFFF)
  11772	            js_throw_value(js, js_make_error(js, "RangeError", "Invalid code point"));
  11773	        n = hpe_utf8_encode((uint32_t)d, enc);
  11774	        jsbuf_add(&b, enc, (size_t)n);
  11775	    }
  ```

- **L11886–11892** · `while` · 7 行 · 嵌套0 · 函数 `utf8_strlen_n`

  ```c
  11886	    while (i < bytes && s[i]) {
  11887	        uint32_t cp = 0;
  11888	        int k = hpe_utf8_next(s + i, &cp);
  11889	        (void)cp;
  11890	        i += (size_t)k;
  11891	        n++;
  11892	    }
  ```

- **L11915–11951** · `for` · 37 行 · 嵌套0 · 函数 `string_split_regex` ⚠ 无界循环、长体37行

  ```c
  11915	    for (;;) {
  11916	        int caps[RE_CAPS] = {0};
  11917	        int i = 0;
  11918	
  11919	        for (i = 0; i < RE_CAPS; i++)
  11920	            caps[i] = -1;
  11921	        m = re ? hpe_regex_search(re, s, off, caps, RE_CAPS) : -1;
  11922	        if (m < 0) {
  11923	            if (limit < 0 || n < limit)
  11924	                array_push_value(js, out, js_string(js, s + off));
  11925	            break;
  11926	        }
  11927	        if (caps[1] < 0)
  11928	            caps[1] = m;
  11929	        if (limit >= 0 && n >= limit)
  11930	            break;
  11931	        array_push_value(js, out, js_string_len(js, s + off, (size_t)(caps[0] - off)));
  11932	        n++;
  11933	        for (i = 0; i < total; i++) {
  11934	            int bi = 2 + i * 2, ei = bi + 1;
  11935	
  11936	            if (limit >= 0 && n >= limit)
  11937	                break;
  11938	            if (bi + 1 < RE_CAPS && caps[bi] >= 0 && caps[ei] >= caps[bi])
  11939	                array_push_value(js, out,
  11940	                                 js_string_len(js, s + caps[bi], (size_t)(caps[ei] - caps[bi])));
  11941	            else
  11942	                array_push_value(js, out, js_undef());
  11943	            n++;
  11944	        }
  11945	        if (caps[1] > caps[0])
  11946	            off = caps[1];
  11947	        else
  11948	            off = caps[0] + 1; /* empty match: advance one byte */
  11949	        if ((size_t)off > sl)
  11950	            break;
  11951	    }
  ```

- **L11919–11920** · `for` · 2 行 · 嵌套1 · 函数 `string_split_regex`

  ```c
  11919	        for (i = 0; i < RE_CAPS; i++)
  11920	            caps[i] = -1;
  ```

- **L11933–11944** · `for` · 12 行 · 嵌套1 · 函数 `string_split_regex`

  ```c
  11933	        for (i = 0; i < total; i++) {
  11934	            int bi = 2 + i * 2, ei = bi + 1;
  11935	
  11936	            if (limit >= 0 && n >= limit)
  11937	                break;
  11938	            if (bi + 1 < RE_CAPS && caps[bi] >= 0 && caps[ei] >= caps[bi])
  11939	                array_push_value(js, out,
  11940	                                 js_string_len(js, s + caps[bi], (size_t)(caps[ei] - caps[bi])));
  11941	            else
  11942	                array_push_value(js, out, js_undef());
  11943	            n++;
  11944	        }
  ```

- **L11975–11980** · `for` · 6 行 · 嵌套0 · 函数 `string_split_plain`

  ```c
  11975	        for (i = 0; i < len; i++) {
  11976	            if (limit >= 0 && n >= limit)
  11977	                break;
  11978	            array_push_value(js, out, utf8_char_at(js, s, i));
  11979	            n++;
  11980	        }
  ```

- **L11983–11996** · `for` · 14 行 · 嵌套0 · 函数 `string_split_plain` ⚠ 无界循环

  ```c
  11983	    for (;;) {
  11984	        const char *hit = NULL;
  11985	
  11986	        if (limit >= 0 && n >= limit)
  11987	            break;
  11988	        hit = strstr(p, sep_s);
  11989	        if (!hit) {
  11990	            array_push_value(js, out, js_string(js, p));
  11991	            break;
  11992	        }
  11993	        array_push_value(js, out, js_string_len(js, p, (size_t)(hit - p)));
  11994	        n++;
  11995	        p = hit + sl;
  11996	    }
  ```

- **L12062–12075** · `for` · 14 行 · 嵌套0 · 函数 `string_concat`

  ```c
  12062	    for (i = 0; i < argc; i++) {
  12063	        const char *piece = str_arg(js, a[i]);
  12064	        size_t pl = strlen(piece);
  12065	        if (len + pl + 1 > cap) {
  12066	            size_t ncap = (len + pl + 1) * 2;
  12067	            char *nb = (char *)hpe_js_alloc(js, ncap);
  12068	            memcpy(nb, out, len);
  12069	            out = nb;
  12070	            cap = ncap;
  12071	        }
  12072	        memcpy(out + len, piece, pl);
  12073	        len += pl;
  12074	        out[len] = '\0';
  12075	    }
  ```

- **L12307–12312** · `for` · 6 行 · 嵌套0 · 函数 `native_set_ctor`

  ```c
  12307	        for (i = 0; i < n; i++) {
  12308	            JsValue v = js_iter_at(js, a[0], i);
  12309	            JsValue one[1] = {0};
  12310	            one[0] = v;
  12311	            set_add(js, js_objval(o), one, 1, NULL);
  12312	        }
  ```

- **L12437–12443** · `for` · 7 行 · 嵌套0 · 函数 `set_values`

  ```c
  12437	        for (i = 0; i < nk; i++) {
  12438	            JsValue v = js_obj_get(js, o->payload_obj, keys[i]);
  12439	            JsValue args[2] = {0};
  12440	            args[0] = v;
  12441	            args[1] = v;
  12442	            call_value(js, NULL, cb, js_undef(), args, 2, 0);
  12443	        }
  ```

- **L12621–12622** · `for` · 2 行 · 嵌套0 · 函数 `string_iter`

  ```c
  12621	    for (i = 0; i < len; i++)
  12622	        array_push_value(js, items, utf8_char_at(js, s, i));
  ```

- **L13045–13046** · `for` · 2 行 · 嵌套0 · 函数 `string_raw`

  ```c
  13045	    for (i = 0; i < n; i++)
  13046	        total += strlen(js_to_string(js, array_get_index(js, raw, i)));
  ```

- **L13047–13048** · `for` · 2 行 · 嵌套0 · 函数 `string_raw`

  ```c
  13047	    for (i = 0; i + 1 < n; i++)
  13048	        total += strlen(js_to_string(js, arg_at(a, argc, i + 1)));
  ```

- **L13050–13061** · `for` · 12 行 · 嵌套0 · 函数 `string_raw`

  ```c
  13050	    for (i = 0; i < n; i++) {
  13051	        char *s = js_to_string(js, array_get_index(js, raw, i));
  13052	        size_t sl = strlen(s);
  13053	        memcpy(out + o, s, sl);
  13054	        o += sl;
  13055	        if (i + 1 < n) {
  13056	            char *s2 = js_to_string(js, arg_at(a, argc, i + 1));
  13057	            size_t sl2 = strlen(s2);
  13058	            memcpy(out + o, s2, sl2);
  13059	            o += sl2;
  13060	        }
  13061	    }
  ```

- **L13103–13109** · `for` · 7 行 · 嵌套0 · 函数 `bigint_str_ok`

  ```c
  13103	    for (; *s; s++) {
  13104	        int d = (*s >= '0' && *s <= '9')   ? *s - '0'
  13105	                : (*s >= 'a' && *s <= 'z') ? *s - 'a' + 10
  13106	                : (*s >= 'A' && *s <= 'Z') ? *s - 'A' + 10 : -1;
  13107	        if (d < 0 || d >= radix)
  13108	            return 0;
  13109	    }
  ```

- **L13414–13415** · `for` · 2 行 · 嵌套0 · 函数 `install_math_fn_table`

  ```c
  13414	    for (i = 0; i < sizeof(fns) / sizeof(fns[0]); i++)
  13415	        def_method(js, math, fns[i].name, fns[i].fn, fns[i].ud);
  ```

- **L13520–13525** · `for` · 6 行 · 嵌套0 · 函数 `console_slot`

  ```c
  13520	    for (i = 0; i < HPE_CONSOLE_SLOTS; i++) {
  13521	        if (g_console_timers[i].label[0] && !strcmp(g_console_timers[i].label, label))
  13522	            return i;
  13523	        if (free_slot < 0 && !g_console_timers[i].label[0])
  13524	            free_slot = i;
  13525	    }
  ```

- **L13652–13655** · `for` · 4 行 · 嵌套0 · 函数 `native_console_table`

  ```c
  13652	        for (i = 0; i < len; i++) {
  13653	            char *s = js_to_string(js, array_get_index(js, v.obj, i));
  13654	            fprintf(out, "%d | %s\n", i, s ? s : "");
  13655	        }
  ```

- **L13660–13663** · `for` · 4 行 · 嵌套0 · 函数 `native_console_table`

  ```c
  13660	        for (i = 0; i < n; i++) {
  13661	            char *s = js_to_string(js, js_obj_get(js, v.obj, keys[i]));
  13662	            fprintf(out, "%s | %s\n", keys[i], s ? s : "");
  13663	        }
  ```

- **L13742–13743** · `for` · 2 行 · 嵌套0 · 函数 `install_console`

  ```c
  13742	    for (i = 0; i < sizeof(methods) / sizeof(methods[0]); i++)
  13743	        def_method(js, console, methods[i].name, methods[i].fn, methods[i].ud);
  ```

- **L13892–13893** · `for` · 2 行 · 嵌套0 · 函数 `proxy_apply_call`

  ```c
  13892	    for (i = 0; i < argc; i++)
  13893	        array_push_value(js, bag, args[i]);
  ```

- **L13924–13925** · `for` · 2 行 · 嵌套0 · 函数 `proxy_new_call`

  ```c
  13924	    for (i = 0; i < argc; i++)
  13925	        array_push_value(js, bag, args[i]);
  ```

- **L14025–14029** · `for` · 5 行 · 嵌套0 · 函数 `fund_own_keys`

  ```c
  14025	        for (i = 0; i < len; i++) {
  14026	            char buf[24] = {0};
  14027	            snprintf(buf, sizeof(buf), "%d", i);
  14028	            array_push_value(js, arr, js_string(js, buf));
  14029	        }
  ```

- **L14033–14034** · `for` · 2 行 · 嵌套0 · 函数 `fund_own_keys`

  ```c
  14033	    for (i = 0; i < nk; i++)
  14034	        array_push_value(js, arr, js_string(js, keys[i]));
  ```

- **L14266–14267** · `for` · 2 行 · 嵌套0 · 函数 `reflect_apply`

  ```c
  14266	    for (i = 0; i < n; i++)
  14267	        args[i] = js_iter_at(js, list, i);
  ```

- **L14291–14292** · `for` · 2 行 · 嵌套0 · 函数 `reflect_construct`

  ```c
  14291	    for (i = 0; i < n; i++)
  14292	        args[i] = js_iter_at(js, list, i);
  ```

- **L14418–14419** · `for` · 2 行 · 嵌套0 · 函数 `install_proxy_reflect`

  ```c
  14418	    for (i = 0; i < sizeof(fns) / sizeof(fns[0]); i++)
  14419	        def_method(js, r, fns[i].name, fns[i].fn, fns[i].ud);
  ```

- **L14496–14508** · `for` · 13 行 · 嵌套0 · 函数 `native_weakmap_ctor`

  ```c
  14496	        for (i = 0; i < n; i++) {
  14497	            JsValue pair = js_iter_at(js, a[0], i);
  14498	            JsValue kv[2] = {0};
  14499	            kv[0] = js_iter_at(js, pair, 0);
  14500	            kv[1] = js_iter_at(js, pair, 1);
  14501	            {
  14502	                const char *k = weak_key(js, kv[0]);
  14503	                if (!k)
  14504	                    js_throw_value(js, js_make_error(js, "TypeError",
  14505	                                                     "Invalid value used as weak map key"));
  14506	                js_obj_set(js, o->payload_obj, k, kv[1]);
  14507	            }
  14508	        }
  ```

- **L14623–14629** · `for` · 7 行 · 嵌套0 · 函数 `native_weakset_ctor`

  ```c
  14623	        for (i = 0; i < n; i++) {
  14624	            const char *k = weak_key(js, js_iter_at(js, a[0], i));
  14625	            if (!k)
  14626	                js_throw_value(js,
  14627	                               js_make_error(js, "TypeError", "Invalid value used in weak set"));
  14628	            js_obj_set(js, o->payload_obj, k, js_bool(1));
  14629	        }
  ```

- **L14940–14944** · `while` · 5 行 · 嵌套0 · 函数 `hpe_js_destroy`

  ```c
  14940	    while (b) {
  14941	        JsBlock *next = b->next;
  14942	        free(b);
  14943	        b = next;
  14944	    }
  ```

- **L14949–14957** · `while` · 9 行 · 嵌套0 · 函数 `hpe_js_destroy`

  ```c
  14949	    while (m) {
  14950	        JsModule *next = m->next;
  14951	        if (m->path)
  14952	            free(m->path);
  14953	        if (m->src)
  14954	            free(m->src);
  14955	        free(m);
  14956	        m = next;
  14957	    }
  ```

- **L15030–15033** · `for` · 4 行 · 嵌套0 · 函数 `eval_common`

  ```c
  15030	        for (i = 0; i < prog->kid_count; i++) {
  15031	            if (exec_stmt(js, env, prog->kids[i]).action != FLOW_NONE)
  15032	                break;
  15033	        }
  ```

- **L15125–15130** · `for` · 6 行 · 嵌套0 · 函数 `js_eval_in_env`

  ```c
  15125	    for (i = 0; i < prog->kid_count; i++) {
  15126	        Flow f = exec_stmt(js, env, prog->kids[i]);
  15127	        result = f.ret;
  15128	        if (f.action != FLOW_NONE)
  15129	            break;
  15130	    }
  ```

#### `src/js/hpe_js_intl.c`（9 个）

- **L208–215** · `while` · 8 行 · 嵌套0 · 函数 `i_locale_tag`

  ```c
    208	    while (tag[i] && tag[i] != '-' && tag[i] != '_') {
    209	        if (!((tag[i] >= 'a' && tag[i] <= 'z') || (tag[i] >= 'A' && tag[i] <= 'Z')))
    210	            return 0;
    211	        if (o + 1 >= cap)
    212	            return 0;
    213	        out[o++] = (char)((tag[i] >= 'A' && tag[i] <= 'Z') ? tag[i] - 'A' + 'a' : tag[i]);
    214	        i++;
    215	    }
  ```

- **L218–234** · `while` · 17 行 · 嵌套0 · 函数 `i_locale_tag`

  ```c
    218	    while (tag[i]) {
    219	        if (tag[i] != '-' && tag[i] != '_')
    220	            return 0;
    221	        i++;
    222	        alnum = 0;
    223	        if (o + 1 >= cap)
    224	            return 0;
    225	        out[o++] = '-';
    226	        while (tag[i] && tag[i] != '-' && tag[i] != '_' && alnum < 8) {
    227	            if (o + 1 >= cap)
    228	                return 0;
    229	            out[o++] = tag[i++];
    230	            alnum++;
    231	        }
    232	        if (alnum == 0)
    233	            return 0;
    234	    }
  ```

- **L226–231** · `while` · 6 行 · 嵌套1 · 函数 `i_locale_tag`

  ```c
    226	        while (tag[i] && tag[i] != '-' && tag[i] != '_' && alnum < 8) {
    227	            if (o + 1 >= cap)
    228	                return 0;
    229	            out[o++] = tag[i++];
    230	            alnum++;
    231	        }
  ```

- **L307–312** · `for` · 6 行 · 嵌套0 · 函数 `nf_group`

  ```c
    307	    for (i = 0; i < ilen; i++) {
    308	        if (i > 0 && (ilen - i) % 3 == 0 && (size_t)o + 2 < cap)
    309	            out[o++] = ',';
    310	        if ((size_t)o + 1 < cap)
    311	            out[o++] = ip[i];
    312	    }
  ```

- **L352–353** · `while` · 2 行 · 嵌套0 · 函数 `nf_parts`

  ```c
    352	    while (flen > minf && dot[flen] == '0')
    353	        dot[flen--] = '\0';
  ```

- **L376–378** · `for` · 3 行 · 嵌套0 · 函数 `nf_currency_symbol`

  ```c
    376	    for (i = 0; i < sizeof(tbl) / sizeof(tbl[0]); i++)
    377	        if (!strcmp(tbl[i].code, code))
    378	            return tbl[i].sym;
  ```

- **L827–837** · `while` · 11 行 · 嵌套0 · 函数 `co_compare_str`

  ```c
    827	    while (*x && *y) {
    828	        unsigned char a = (unsigned char)*x, b = (unsigned char)*y;
    829	        if (a >= 'A' && a <= 'Z')
    830	            a = (unsigned char)(a - 'A' + 'a');
    831	        if (b >= 'A' && b <= 'Z')
    832	            b = (unsigned char)(b - 'A' + 'a');
    833	        if (a != b)
    834	            return a < b ? -1 : 1;
    835	        x++;
    836	        y++;
    837	    }
  ```

- **L951–958** · `for` · 8 行 · 嵌套0 · 函数 `intl_supported_locales`

  ```c
    951	    for (i = 0; i < n; i++) {
    952	        char tag[48] = {0};
    953	        JsValue item = in.t == JS_STR ? in : js_obj_get(js, in.obj, js_num_to_string(js, (double)i));
    954	        if (item.t != JS_STR || !item.str || !i_locale_tag(item.str, tag, sizeof(tag)))
    955	            continue;
    956	        js_obj_set(js, out, js_num_to_string(js, (double)count), js_string(js, tag));
    957	        count++;
    958	    }
  ```

- **L1081–1084** · `for` · 4 行 · 嵌套0 · 函数 `rt_unit_word`

  ```c
   1081	    for (i = 0; longs[i]; i++)
   1082	        if (!strcmp(unit, longs[i]))
   1083	            return !strcmp(style, "short") ? shorts[i]
   1084	                 : !strcmp(style, "narrow") ? narrows[i] : longs[i];
  ```

#### `src/js/hpe_js_mutation.c`（5 个）

- **L123–128** · `for` · 6 行 · 嵌套0 · 函数 `observes_node`

  ```c
    123	    for (; n; n = n->parent) {
    124	        if (n == o->target)
    125	            return 1;
    126	        if (!o->subtree)
    127	            return 0;
    128	    }
  ```

- **L149–151** · `for` · 3 行 · 嵌套0 · 函数 `attr_passes_filter`

  ```c
    149	    for (i = 0; i < o->attr_filter_count; i++)
    150	        if (o->attr_filter[i] && !strcmp(o->attr_filter[i], name))
    151	            return 1;
  ```

- **L211–214** · `for` · 4 行 · 嵌套0 · 函数 `take_records_value`

  ```c
    211	    for (; r; r = r->next) {
    212	        snprintf(key, sizeof(key), "%d", n++);
    213	        js_obj_set(js, arr, key, record_to_object(js, o, r));
    214	    }
  ```

- **L299–321** · `for` · 23 行 · 嵌套0 · 函数 `mutation_bridge`

  ```c
    299	    for (o = st->observers; o; o = o->next) {
    300	        int match = 0;
    301	        JsMutationRecord *r = NULL;
    302	
    303	        if (kind == HPE_MUT_CHILD_LIST)
    304	            match = o->child_list && observes_node(o, target);
    305	        else if (kind == HPE_MUT_ATTR)
    306	            match = o->attributes && observes_node(o, target) && attr_passes_filter(o, name);
    307	        else if (kind == HPE_MUT_TEXT)
    308	            match = o->character_data && observes_node(o, target);
    309	        if (!match)
    310	            continue;
    311	
    312	        r = record_new(js);
    313	        r->type = kind;
    314	        r->target = target;
    315	        if (kind == HPE_MUT_ATTR && name)
    316	            r->attribute_name = hpe_js_strdup(js, name);
    317	        if (old_value)
    318	            r->old_value = hpe_js_strdup(js, old_value);
    319	        record_push(o, r);
    320	        queue_delivery(js, o);
    321	    }
  ```

- **L406–411** · `for` · 6 行 · 嵌套0 · 函数 `observer_observe`

  ```c
    406	            for (i = 0; i < n; i++) {
    407	                char key[16] = {0};
    408	                snprintf(key, sizeof(key), "%d", i);
    409	                o->attr_filter[o->attr_filter_count++] =
    410	                    hpe_js_strdup(js, js_to_string(js, js_obj_get(js, filter.obj, key)));
    411	            }
  ```

#### `src/js/hpe_js_observer.c`（7 个）

- **L102–109** · `for` · 8 行 · 嵌套0 · 函数 `scan_resize`

  ```c
    102	    for (e = o->head; e; e = e->next) {
    103	        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    104	        hpe_js_dom_node_rect(js, e->target, &x, &y, &w, &h);
    105	        if (!e->primed || w != e->w || h != e->h)
    106	            e->changed = 1;
    107	        e->x = x; e->y = y; e->w = w; e->h = h;
    108	        e->primed = 1;
    109	    }
  ```

- **L127–138** · `for` · 12 行 · 嵌套0 · 函数 `scan_intersection`

  ```c
    127	    for (e = o->head; e; e = e->next) {
    128	        int hit = 0, now = 0;
    129	        float r = 0;
    130	        hpe_js_dom_node_rect(js, e->target, &e->x, &e->y, &e->w, &e->h);
    131	        r = ratio_of(e->x, e->y, e->w, e->h, vw, vh, &hit);
    132	        now = hit && r >= o->threshold;
    133	        if (!e->primed || now != e->intersecting)
    134	            e->changed = 1;
    135	        e->intersecting = now;
    136	        e->ratio = r;
    137	        e->primed = 1;
    138	    }
  ```

- **L151–153** · `for` · 3 行 · 嵌套0 · 函数 `has_changes`

  ```c
    151	    for (e = o->head; e; e = e->next)
    152	        if (e->changed)
    153	            return 1;
  ```

- **L264–272** · `for` · 9 行 · 嵌套0 · 函数 `deliver`

  ```c
    264	    for (e = o->head; e; e = e->next) {
    265	        char key[16] = {0};
    266	        if (!e->changed)
    267	            continue;
    268	        snprintf(key, sizeof(key), "%d", n++);
    269	        js_obj_set(js, arr, key, o->kind == 0 ? resize_entry(js, e)
    270	                                              : intersection_entry(js, e, vw, vh));
    271	        e->changed = 0;
    272	    }
  ```

- **L304–306** · `for` · 3 行 · 嵌套0 · 函数 `obs_observe`

  ```c
    304	    for (e = o->head; e; e = e->next)
    305	        if (e->target == n)
    306	            return js_undef();
  ```

- **L342–348** · `while` · 7 行 · 嵌套0 · 函数 `obs_unobserve`

  ```c
    342	    while (*pp) {
    343	        if ((*pp)->target == n) {
    344	            *pp = (*pp)->next;
    345	            break;
    346	        }
    347	        pp = &(*pp)->next;
    348	    }
  ```

- **L473–482** · `for` · 10 行 · 嵌套0 · 函数 `hpe_js_observers_pump`

  ```c
    473	    for (o = st->head; o; o = o->next) {
    474	        if (o->disconnected)
    475	            continue;
    476	        if (o->kind == 0)
    477	            scan_resize(js, o);
    478	        else
    479	            scan_intersection(js, o);
    480	        if (has_changes(o))
    481	            deliver(js, o);
    482	    }
  ```

#### `src/js/hpe_js_parser.c`（66 个）

- **L138–144** · `for` · 7 行 · 嵌套0 · 函数 `lex_read_hex`

  ```c
    138	    for (i = 0; i < max && lx->pos < lx->len; i++) {
    139	        int d = lex_hex_digit(lx->src[lx->pos]);
    140	        if (d < 0)
    141	            break;
    142	        v = v * 16 + (uint32_t)d;
    143	        lx->pos++;
    144	    }
  ```

- **L266–278** · `while` · 13 行 · 嵌套0 · 函数 `lex_string`

  ```c
    266	    while (lx->pos < lx->len && lx->src[lx->pos] != quote) {
    267	        char c = lx->src[lx->pos];
    268	        if (c == '\\' && lx->pos + 1 < lx->len) {
    269	            lx->pos++;
    270	            lex_escape(lx, buf, &n, cap);
    271	            continue;
    272	        }
    273	        if (c == '\n')
    274	            lx->line++;
    275	        if (n + 1 < cap)
    276	            buf[n++] = c;
    277	        lx->pos++;
    278	    }
  ```

- **L305–317** · `while` · 13 行 · 嵌套0 · 函数 `lex_hex_number`

  ```c
    305	    while (lx->pos < lx->len && *n < cap - 1) {
    306	        char c = lx->src[lx->pos];
    307	        if (c == '_') {
    308	            lx->pos++;
    309	            continue;
    310	        }
    311	        if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) {
    312	            buf[(*n)++] = c;
    313	            lx->pos++;
    314	        } else {
    315	            break;
    316	        }
    317	    }
  ```

- **L337–349** · `while` · 13 行 · 嵌套0 · 函数 `lex_radix_number`

  ```c
    337	    while (lx->pos < lx->len) {
    338	        char c = lx->src[lx->pos];
    339	        if (c == '_') {
    340	            lx->pos++;
    341	            continue;
    342	        }
    343	        if (c >= '0' && c < (char)('0' + radix)) {
    344	            acc = acc * (unsigned)radix + (unsigned)(c - '0');
    345	            lx->pos++;
    346	        } else {
    347	            break;
    348	        }
    349	    }
  ```

- **L367–373** · `while` · 7 行 · 嵌套0 · 函数 `lex_decimal_number`

  ```c
    367	    while (lx->pos < lx->len && *n < cap - 1 &&
    368	           ((lx->src[lx->pos] >= '0' && lx->src[lx->pos] <= '9') ||
    369	            lx->src[lx->pos] == '.' || lx->src[lx->pos] == '_')) {
    370	        if (lx->src[lx->pos] != '_')
    371	            buf[(*n)++] = lx->src[lx->pos];
    372	        lx->pos++;
    373	    }
  ```

- **L379–381** · `while` · 3 行 · 嵌套0 · 函数 `lex_decimal_number`

  ```c
    379	        while (lx->pos < lx->len && lx->src[lx->pos] >= '0' && lx->src[lx->pos] <= '9' &&
    380	               *n < cap - 1)
    381	            buf[(*n)++] = lx->src[lx->pos++];
  ```

- **L420–432** · `for` · 13 行 · 嵌套0 · 函数 `lex_bigint_literal`

  ```c
    420	    for (; i < end && n < sizeof(buf) - 1; i++) {
    421	        char c = lx->src[i];
    422	        int d = 0;
    423	        if (c == '_')
    424	            continue;
    425	        d = (c >= '0' && c <= '9') ? c - '0'
    426	            : (c >= 'a' && c <= 'z') ? c - 'a' + 10
    427	            : (c >= 'A' && c <= 'Z') ? c - 'A' + 10 : -1;
    428	        /* BigInt literals are integers only: a fraction or exponent is a syntax error */
    429	        if (d < 0 || d >= radix)
    430	            js_error(lx->js, line, "invalid BigInt literal");
    431	        buf[n++] = c;
    432	    }
  ```

- **L520–522** · `for` · 3 行 · 嵌套0 · 函数 `lex_regex_allowed`

  ```c
    520	        for (i = 0; kw[i]; i++)
    521	            if (!strcmp(t->text, kw[i]))
    522	                return 1;
  ```

- **L550–573** · `while` · 24 行 · 嵌套0 · 函数 `lex_regex_body`

  ```c
    550	    while (i < lx->len) {
    551	        char c = lx->src[i];
    552	        if (c == '\\') {
    553	            i += 2;
    554	            continue;
    555	        }
    556	        if (c == '[') {
    557	            in_class = 1;
    558	            i++;
    559	            continue;
    560	        }
    561	        if (c == ']') {
    562	            in_class = 0;
    563	            i++;
    564	            continue;
    565	        }
    566	        if (c == '/' && !in_class)
    567	            return i;
    568	        if (c == '\n') {
    569	            js_error(lx->js, start_line, "unterminated regular expression");
    570	            return lx->len;
    571	        }
    572	        i++;
    573	    }
  ```

- **L596–597** · `while` · 2 行 · 嵌套0 · 函数 `lex_regex_emit`

  ```c
    596	    while (j < lx->len && lex_ident_char(lx->src[j]))
    597	        j++;
  ```

- **L645–651** · `while` · 7 行 · 嵌套0 · 函数 `scan_skip_string`

  ```c
    645	    while (j < lx->len && lx->src[j] != q) {
    646	        if (lx->src[j] == '\\')
    647	            j++;
    648	        if (j < lx->len && lx->src[j] == '\n')
    649	            (*lines)++;
    650	        j++;
    651	    }
  ```

- **L670–696** · `while` · 27 行 · 嵌套0 · 函数 `scan_skip_substitution`

  ```c
    670	    while (j < lx->len && depth) {
    671	        char d = lx->src[j];
    672	        if (d == '{') {
    673	            depth++;
    674	            j++;
    675	        } else if (d == '}') {
    676	            depth--;
    677	            j++;
    678	        } else if (d == '"' || d == '\'') {
    679	            j = scan_skip_string(lx, j, d, lines);
    680	        } else if (d == '`') {
    681	            j = scan_template(lx, j, lines);
    682	        } else if (d == '/' && j + 1 < lx->len && lx->src[j + 1] == '/') {
    683	            while (j < lx->len && lx->src[j] != '\n')
    684	                j++;
    685	        } else if (d == '/' && j + 1 < lx->len && lx->src[j + 1] == '*') {
    686	            j += 2;
    687	            while (j + 1 < lx->len && !(lx->src[j] == '*' && lx->src[j + 1] == '/')) {
    688	                if (lx->src[j] == '\n')
    689	                    (*lines)++;
    690	                j++;
    691	            }
    692	            j += 2;
    693	        } else {
    694	            j++;
    695	        }
    696	    }
  ```

- **L683–684** · `while` · 2 行 · 嵌套1 · 函数 `scan_skip_substitution`

  ```c
    683	            while (j < lx->len && lx->src[j] != '\n')
    684	                j++;
  ```

- **L687–691** · `while` · 5 行 · 嵌套1 · 函数 `scan_skip_substitution`

  ```c
    687	            while (j + 1 < lx->len && !(lx->src[j] == '*' && lx->src[j + 1] == '/')) {
    688	                if (lx->src[j] == '\n')
    689	                    (*lines)++;
    690	                j++;
    691	            }
  ```

- **L716–734** · `while` · 19 行 · 嵌套0 · 函数 `scan_template`

  ```c
    716	    while (i < lx->len) {
    717	        char c = lx->src[i];
    718	        if (c == '\\') {
    719	            i += 2;
    720	            continue;
    721	        }
    722	        if (c == '`')
    723	            return i + 1;
    724	        if (c == '\n') {
    725	            (*lines)++;
    726	            i++;
    727	            continue;
    728	        }
    729	        if (c == '$' && i + 1 < lx->len && lx->src[i + 1] == '{') {
    730	            i = scan_skip_substitution(lx, i + 2, lines);
    731	            continue;
    732	        }
    733	        i++;
    734	    }
  ```

- **L782–783** · `while` · 2 行 · 嵌套0 · 函数 `lex_skip_trivia`

  ```c
    782	        while (lx->pos < lx->len && lx->src[lx->pos] != '\n')
    783	            lx->pos++;
  ```

- **L788–793** · `while` · 6 行 · 嵌套0 · 函数 `lex_skip_trivia`

  ```c
    788	        while (lx->pos + 1 < lx->len &&
    789	               !(lx->src[lx->pos] == '*' && lx->src[lx->pos + 1] == '/')) {
    790	            if (lx->src[lx->pos] == '\n')
    791	                lx->line++;
    792	            lx->pos++;
    793	        }
  ```

- **L815–817** · `for` · 3 行 · 嵌套0 · 函数 `lex_match_punct`

  ```c
    815	    for (i = 0; k_puncts4[i]; i++)
    816	        if (lx->pos + 4 <= lx->len && strncmp(lx->src + lx->pos, k_puncts4[i], 4) == 0) {
    817	            lex_add(lx, T_PUNCT, 0, k_puncts4[i], 4, lx->line);
  ```

- **L821–823** · `for` · 3 行 · 嵌套0 · 函数 `lex_match_punct`

  ```c
    821	    for (i = 0; k_puncts3[i]; i++)
    822	        if (lx->pos + 3 <= lx->len && strncmp(lx->src + lx->pos, k_puncts3[i], 3) == 0) {
    823	            lex_add(lx, T_PUNCT, 0, k_puncts3[i], 3, lx->line);
  ```

- **L827–832** · `for` · 6 行 · 嵌套0 · 函数 `lex_match_punct`

  ```c
    827	    for (i = 0; k_puncts2[i]; i++)
    828	        if (lx->pos + 2 <= lx->len && strncmp(lx->src + lx->pos, k_puncts2[i], 2) == 0) {
    829	            /* `?.3` is a ternary, not optional chaining */
    830	            if (!strcmp(k_puncts2[i], "?.") && lx->pos + 2 < lx->len &&
    831	                lx->src[lx->pos + 2] >= '0' && lx->src[lx->pos + 2] <= '9')
    832	                continue;
  ```

- **L837–839** · `for` · 3 行 · 嵌套0 · 函数 `lex_match_punct`

  ```c
    837	    for (i = 0; k_puncts1[i]; i++)
    838	        if (lx->src[lx->pos] == k_puncts1[i][0]) {
    839	            lex_add(lx, T_PUNCT, 0, k_puncts1[i], 1, lx->line);
  ```

- **L876–906** · `while` · 31 行 · 嵌套0 · 函数 `lex_all` ⚠ 长体31行

  ```c
    876	    while (lx->pos < lx->len) {
    877	        char c = lx->src[lx->pos];
    878	
    879	        if (lex_skip_trivia(lx))
    880	            continue;
    881	        if (c == '"' || c == '\'') {
    882	            lex_string(lx, c);
    883	            continue;
    884	        }
    885	        if (c == '`') {
    886	            lex_template(lx);
    887	            continue;
    888	        }
    889	        if (c == '/' && lex_regex_allowed(lx)) {
    890	            lex_regex(lx);
    891	            continue;
    892	        }
    893	        if (lex_at_number(lx)) {
    894	            lex_number(lx);
    895	            continue;
    896	        }
    897	        if (lex_ident_start(c)) {
    898	            size_t start = lx->pos;
    899	            while (lx->pos < lx->len && lex_ident_char(lx->src[lx->pos]))
    900	                lx->pos++;
    901	            lex_add(lx, T_IDENT, 0, lx->src + start, lx->pos - start, lx->line);
    902	            continue;
    903	        }
    904	        if (!lex_match_punct(lx))
    905	            js_error(lx->js, lx->line, "unexpected character '%c'", c);
    906	    }
  ```

- **L899–900** · `while` · 2 行 · 嵌套1 · 函数 `lex_all`

  ```c
    899	            while (lx->pos < lx->len && lex_ident_char(lx->src[lx->pos]))
    900	                lx->pos++;
  ```

- **L933–941** · `while` · 9 行 · 嵌套0 · 函数 `p_directive_strict`

  ```c
    933	    while (i < p->ntok && p->t[i].type == T_STR) {
    934	        if (p->t[i].text && !strcmp(p->t[i].text, "use strict"))
    935	            return 1;
    936	        if (i + 1 < p->ntok && p->t[i + 1].type == T_PUNCT &&
    937	            !strcmp(p->t[i + 1].text, ";"))
    938	            i += 2;
    939	        else
    940	            i += 1;
    941	    }
  ```

- **L1111–1113** · `for` · 3 行 · 嵌套0 · 函数 `p_reserved`

  ```c
   1111	    for (i = 0; kw[i]; i++)
   1112	        if (!strcmp(word, kw[i]))
   1113	            return 1;
  ```

- **L1149–1162** · `for` · 14 行 · 嵌套0 · 函数 `p_skip_balanced`

  ```c
   1149	    for (; i < p->ntok; i++) {
   1150	        Tok *t = &p->t[i];
   1151	        if (t->type == T_EOF)
   1152	            return -1;
   1153	        if (t->type != T_PUNCT)
   1154	            continue;
   1155	        if (!strcmp(t->text, "(") || !strcmp(t->text, "[") || !strcmp(t->text, "{"))
   1156	            depth++;
   1157	        else if (!strcmp(t->text, ")") || !strcmp(t->text, "]") || !strcmp(t->text, "}")) {
   1158	            depth--;
   1159	            if (depth == 0)
   1160	                return i + 1;
   1161	        }
   1162	    }
  ```

- **L1199–1210** · `while` · 12 行 · 嵌套0 · 函数 `p_binding_array`

  ```c
   1199	    while (!p_is(p, "]")) {
   1200	        if (p_is(p, ",")) {
   1201	            js_node_add(p->js, arr, NULL); /* hole */
   1202	            p_advance(p);
   1203	            continue;
   1204	        }
   1205	        js_node_add(p->js, arr, p_binding_element(p));
   1206	        if (p_is(p, ","))
   1207	            p_advance(p);
   1208	        else
   1209	            break;
   1210	    }
  ```

- **L1272–1285** · `while` · 14 行 · 嵌套0 · 函数 `p_binding_object`

  ```c
   1272	    while (!p_is(p, "}")) {
   1273	        if (p_is(p, "...")) {
   1274	            JsNode *rest = p_node(p, JS_N_PAT_REST);
   1275	            p_advance(p);
   1276	            js_node_add(p->js, rest, p_binding_target(p));
   1277	            js_node_add(p->js, obj, rest);
   1278	        } else {
   1279	            p_binding_obj_pair(p, obj);
   1280	        }
   1281	        if (p_is(p, ","))
   1282	            p_advance(p);
   1283	        else
   1284	            break;
   1285	    }
  ```

- **L1386–1392** · `for` · 7 行 · 嵌套0 · 函数 `chunk_read_hex`

  ```c
   1386	    for (k = 0; k < maxk && *i < n; k++) {
   1387	        int d = lex_hex_digit(s[*i]);
   1388	        if (d < 0)
   1389	            break;
   1390	        cp = cp * 16 + (uint32_t)d;
   1391	        (*i)++;
   1392	    }
  ```

- **L1412–1418** · `while` · 7 行 · 嵌套0 · 函数 `chunk_read_hex_braced`

  ```c
   1412	    while (*i < n && s[*i] != '}') {
   1413	        int d = lex_hex_digit(s[*i]);
   1414	        if (d < 0)
   1415	            break;
   1416	        cp = cp * 16 + (uint32_t)d;
   1417	        (*i)++;
   1418	    }
  ```

- **L1513–1522** · `while` · 10 行 · 嵌套0 · 函数 `decode_chunk`

  ```c
   1513	    while (i < n && o + 1 < cap) {
   1514	        char c = s[i];
   1515	        if (c == '\\' && i + 1 < n) {
   1516	            i++;
   1517	            chunk_escape(s, n, &i, out, cap, &o);
   1518	            continue;
   1519	        }
   1520	        out[o++] = c;
   1521	        i++;
   1522	    }
  ```

- **L1585–1593** · `for` · 9 行 · 嵌套0 · 函数 `p_template_add_chunk`

  ```c
   1585	    for (i = 0; i < n; i++) { /* normalise CRLF / lone CR to LF */
   1586	        if (s[start + i] == '\r') {
   1587	            norm[no++] = '\n';
   1588	            if (i + 1 < n && s[start + i + 1] == '\n')
   1589	                i++;
   1590	        } else {
   1591	            norm[no++] = s[start + i];
   1592	        }
   1593	    }
  ```

- **L1627–1652** · `while` · 26 行 · 嵌套0 · 函数 `p_template_scan_sub`

  ```c
   1627	    while (j < len && depth) {
   1628	        char c = s[j];
   1629	        if (c == '{') {
   1630	            depth++;
   1631	        } else if (c == '}') {
   1632	            depth--;
   1633	        } else if (c == '`') {
   1634	            int lines = 0;
   1635	            Lexer tmp = {0};
   1636	            memset(&tmp, 0, sizeof(tmp));
   1637	            tmp.js = js;
   1638	            tmp.src = s;
   1639	            tmp.len = len;
   1640	            j = scan_template(&tmp, j, &lines);
   1641	            continue;
   1642	        } else if (c == '"' || c == '\'') {
   1643	            char q = c;
   1644	            j++;
   1645	            while (j < len && s[j] != q) {
   1646	                if (s[j] == '\\')
   1647	                    j++;
   1648	                j++;
   1649	            }
   1650	        }
   1651	        j++;
   1652	    }
  ```

- **L1645–1649** · `while` · 5 行 · 嵌套1 · 函数 `p_template_scan_sub`

  ```c
   1645	            while (j < len && s[j] != q) {
   1646	                if (s[j] == '\\')
   1647	                    j++;
   1648	                j++;
   1649	            }
  ```

- **L1674–1691** · `while` · 18 行 · 嵌套0 · 函数 `p_scan_chunks`

  ```c
   1674	    while (i < len) {
   1675	        size_t start = i;
   1676	        while (i < len && s[i] != '`' && !(s[i] == '$' && i + 1 < len && s[i + 1] == '{')) {
   1677	            if (s[i] == '\\' && i + 1 < len)
   1678	                i += 2;
   1679	            else
   1680	                i++;
   1681	        }
   1682	        p_template_add_chunk(p, cooked, raw, s, start, i);
   1683	        if (i >= len || s[i] == '`')
   1684	            break;
   1685	        {
   1686	            size_t es = i + 2; /* past ${ */
   1687	            size_t j = p_template_scan_sub(p->js, s, len, es);
   1688	            js_node_add(p->js, subs, parse_sub_expression(p->js, s + es, j - 1 - es));
   1689	            i = j;
   1690	        }
   1691	    }
  ```

- **L1676–1681** · `while` · 6 行 · 嵌套1 · 函数 `p_scan_chunks`

  ```c
   1676	        while (i < len && s[i] != '`' && !(s[i] == '$' && i + 1 < len && s[i + 1] == '{')) {
   1677	            if (s[i] == '\\' && i + 1 < len)
   1678	                i += 2;
   1679	            else
   1680	                i++;
   1681	        }
  ```

- **L1756–1775** · `for` · 20 行 · 嵌套0 · 函数 `p_check_dup_params`

  ```c
   1756	    for (i = 0; i < params->kid_count; i++) {
   1757	        JsNode *el = params->kids[i];
   1758	        JsNode *tgt = NULL;
   1759	        if (!el)
   1760	            continue;
   1761	        if (n >= 64)
   1762	            return;
   1763	        if (el->kind == JS_N_PAT_REST || el->kind == JS_N_PAT_DEFAULT)
   1764	            tgt = el->kids[0];
   1765	        else
   1766	            tgt = el;
   1767	        if (!tgt || tgt->kind != JS_N_IDENT)
   1768	            return; /* destructuring present: skip the duplicate check */
   1769	        for (j = 0; j < n; j++)
   1770	            if (!strcmp(names[j], tgt->str))
   1771	                js_error(p->js, p_line(p),
   1772	                         "duplicate parameter name '%s' not allowed in strict mode",
   1773	                         tgt->str);
   1774	        names[n++] = tgt->str;
   1775	    }
  ```

- **L1769–1773** · `for` · 5 行 · 嵌套1 · 函数 `p_check_dup_params`

  ```c
   1769	        for (j = 0; j < n; j++)
   1770	            if (!strcmp(names[j], tgt->str))
   1771	                js_error(p->js, p_line(p),
   1772	                         "duplicate parameter name '%s' not allowed in strict mode",
   1773	                         tgt->str);
  ```

- **L1813–1822** · `while` · 10 行 · 嵌套0 · 函数 `p_function`

  ```c
   1813	    while (!p_is(p, ")")) {
   1814	        if (p_is(p, "...") || p_cur(p)->type == T_IDENT || p_pattern_start(p))
   1815	            js_node_add(p->js, params, p_binding_element(p));
   1816	        else
   1817	            js_error(p->js, p_line(p), "parameter expected");
   1818	        if (p_is(p, ","))
   1819	            p_advance(p);
   1820	        else
   1821	            break;
   1822	    }
  ```

- **L1913–1919** · `while` · 7 行 · 嵌套0 · 函数 `p_arrow_params`

  ```c
   1913	    while (!p_is(p, ")")) {
   1914	        js_node_add(p->js, params, p_binding_element(p));
   1915	        if (p_is(p, ","))
   1916	            p_advance(p);
   1917	        else
   1918	            break;
   1919	    }
  ```

- **L2104–2110** · `while` · 7 行 · 嵌套0 · 函数 `p_obj_method`

  ```c
   2104	    while (!p_is(p, ")")) {
   2105	        js_node_add(p->js, params, p_binding_element(p));
   2106	        if (p_is(p, ","))
   2107	            p_advance(p);
   2108	        else
   2109	            break;
   2110	    }
  ```

- **L2184–2218** · `while` · 35 行 · 嵌套0 · 函数 `p_object_props` ⚠ 长体35行

  ```c
   2184	    while (!p_is(p, "}")) {
   2185	        ObjMemberFlags f = {0};
   2186	        char *key = NULL;
   2187	        JsNode *computed = NULL;
   2188	
   2189	        if (p_is(p, "...")) {
   2190	            JsNode *sp = p_node(p, JS_N_SPREAD);
   2191	            p_advance(p);
   2192	            js_node_add(p->js, sp, p_assignment(p));
   2193	            js_node_add(p->js, obj, sp);
   2194	            if (p_is(p, ","))
   2195	                p_advance(p);
   2196	            continue;
   2197	        }
   2198	        p_obj_member_prefix(p, &f);
   2199	        if (!p_property_name(p, &key, &computed)) {
   2200	            js_error(p->js, p_line(p), "object key expected");
   2201	            break;
   2202	        }
   2203	        if (p_is(p, "(")) {
   2204	            p_obj_method(p, obj, key, computed, &f);
   2205	        } else if (p_is(p, ":")) {
   2206	            p_obj_colon_prop(p, obj, key, computed);
   2207	        } else {
   2208	            if (!key) {
   2209	                js_error(p->js, p_line(p), "invalid shorthand property");
   2210	                break;
   2211	            }
   2212	            p_obj_shorthand_prop(p, obj, key);
   2213	        }
   2214	        if (p_is(p, ","))
   2215	            p_advance(p);
   2216	        else
   2217	            break;
   2218	    }
  ```

- **L2313–2317** · `while` · 5 行 · 嵌套0 · 函数 `p_class_static_block`

  ```c
   2313	    while (!p_is(p, "}")) {
   2314	        if (p_cur(p)->type == T_EOF)
   2315	            js_error(p->js, p_line(p), "unexpected end of input");
   2316	        js_node_add(p->js, member, p_statement(p));
   2317	    }
  ```

- **L2373–2379** · `while` · 7 行 · 嵌套0 · 函数 `p_class_method`

  ```c
   2373	    while (!p_is(p, ")")) {
   2374	        js_node_add(p->js, params, p_binding_element(p));
   2375	        if (p_is(p, ","))
   2376	            p_advance(p);
   2377	        else
   2378	            break;
   2379	    }
  ```

- **L2436–2460** · `while` · 25 行 · 嵌套0 · 函数 `p_class_body`

  ```c
   2436	    while (!p_is(p, "}")) {
   2437	        ClassMemberFlags f = {0};
   2438	        char *key = NULL;
   2439	        JsNode *computed = NULL;
   2440	
   2441	        if (p_cur(p)->type == T_EOF)
   2442	            js_error(p->js, p_line(p), "unexpected end of input in class body");
   2443	        if (p_is(p, ";")) {
   2444	            p_advance(p);
   2445	            continue;
   2446	        }
   2447	        p_class_member_prefix(p, &f);
   2448	        if (f.is_static && p_is(p, "{")) {
   2449	            p_class_static_block(p, members);
   2450	            continue;
   2451	        }
   2452	        if (!p_property_name(p, &key, &computed)) {
   2453	            js_error(p->js, p_line(p), "class member name expected");
   2454	            break;
   2455	        }
   2456	        if (p_is(p, "("))
   2457	            p_class_method(p, members, key, computed, &f);
   2458	        else
   2459	            p_class_field(p, members, key, computed, &f);
   2460	    }
  ```

- **L2513–2526** · `while` · 14 行 · 嵌套0 · 函数 `p_call_args`

  ```c
   2513	    while (!p_is(p, ")")) {
   2514	        if (p_is(p, "...")) {
   2515	            JsNode *sp = p_node(p, JS_N_SPREAD);
   2516	            p_advance(p);
   2517	            js_node_add(p->js, sp, p_assignment(p));
   2518	            js_node_add(p->js, call, sp);
   2519	        } else {
   2520	            js_node_add(p->js, call, p_assignment(p));
   2521	        }
   2522	        if (p_is(p, ","))
   2523	            p_advance(p);
   2524	        else
   2525	            break;
   2526	    }
  ```

- **L2631–2652** · `for` · 22 行 · 嵌套0 · 函数 `p_member_tail` ⚠ 无界循环

  ```c
   2631	    for (;;) {
   2632	        if (p_is(p, "?.")) {
   2633	            base = p_member_optional(p, base, allow_call);
   2634	            continue;
   2635	        }
   2636	        if (p_is(p, ".")) {
   2637	            base = p_member_dot(p, base);
   2638	        } else if (p_is(p, "[")) {
   2639	            base = p_member_index(p, base, 0);
   2640	        } else if (allow_call && p_is(p, "(")) {
   2641	            JsNode *call = p_node(p, JS_N_CALL);
   2642	            js_node_add(p->js, call, base);
   2643	            p_call_args(p, call);
   2644	            base = call;
   2645	        } else if (p_cur(p)->type == T_TEMPLATE) {
   2646	            /* MemberExpression TemplateLiteral forms a tagged template */
   2647	            base = p_tagged_template(p, base);
   2648	        } else {
   2649	            /* a bare `super` may only be followed by `.`, `[` or `(` */
   2650	            break;
   2651	        }
   2652	    }
  ```

- **L2854–2872** · `while` · 19 行 · 嵌套0 · 函数 `p_array_literal`

  ```c
   2854	    while (!p_is(p, "]")) {
   2855	        if (p_is(p, ",")) {
   2856	            js_node_add(p->js, n, NULL); /* hole */
   2857	            p_advance(p);
   2858	            continue;
   2859	        }
   2860	        if (p_is(p, "...")) {
   2861	            JsNode *sp = p_node(p, JS_N_SPREAD);
   2862	            p_advance(p);
   2863	            js_node_add(p->js, sp, p_assignment(p));
   2864	            js_node_add(p->js, n, sp);
   2865	        } else {
   2866	            js_node_add(p->js, n, p_assignment(p));
   2867	        }
   2868	        if (p_is(p, ","))
   2869	            p_advance(p);
   2870	        else
   2871	            break;
   2872	    }
  ```

- **L3201–3205** · `while` · 5 行 · 嵌套0 · 函数 `p_mul`

  ```c
   3201	    while (p_is(p, "*") || p_is(p, "/") || p_is(p, "%")) {
   3202	        int code = p_is(p, "*") ? JS_OP_MUL : (p_is(p, "/") ? JS_OP_DIV : JS_OP_MOD);
   3203	        p_advance(p);
   3204	        l = p_bin_make(p, code, l, p_exp(p));
   3205	    }
  ```

- **L3221–3225** · `while` · 5 行 · 嵌套0 · 函数 `p_add`

  ```c
   3221	    while (p_is(p, "+") || p_is(p, "-")) {
   3222	        int code = p_is(p, "+") ? JS_OP_ADD : JS_OP_SUB;
   3223	        p_advance(p);
   3224	        l = p_bin_make(p, code, l, p_mul(p));
   3225	    }
  ```

- **L3241–3245** · `while` · 5 行 · 嵌套0 · 函数 `p_shift`

  ```c
   3241	    while (p_is(p, "<<") || p_is(p, ">>") || p_is(p, ">>>")) {
   3242	        int code = p_is(p, "<<") ? JS_OP_SHL : p_is(p, ">>") ? JS_OP_SHR : JS_OP_USHR;
   3243	        p_advance(p);
   3244	        l = p_bin_make(p, code, l, p_add(p));
   3245	    }
  ```

- **L3261–3278** · `for` · 18 行 · 嵌套0 · 函数 `p_rel` ⚠ 无界循环

  ```c
   3261	    for (;;) {
   3262	        if (p_is(p, "<") || p_is(p, ">") || p_is(p, "<=") || p_is(p, ">=")) {
   3263	            int code = p_is(p, "<")   ? JS_OP_LT
   3264	                       : p_is(p, ">") ? JS_OP_GT
   3265	                       : p_is(p, "<=") ? JS_OP_LE
   3266	                                       : JS_OP_GE;
   3267	            p_advance(p);
   3268	            l = p_bin_make(p, code, l, p_shift(p));
   3269	        } else if (p_is_ident(p, "instanceof")) {
   3270	            p_advance(p);
   3271	            l = p_bin_make(p, JS_OP_INSTANCEOF, l, p_shift(p));
   3272	        } else if (p_is_ident(p, "in")) {
   3273	            p_advance(p);
   3274	            l = p_bin_make(p, JS_OP_IN, l, p_shift(p));
   3275	        } else {
   3276	            break;
   3277	        }
   3278	    }
  ```

- **L3294–3301** · `while` · 8 行 · 嵌套0 · 函数 `p_eq`

  ```c
   3294	    while (p_is(p, "==") || p_is(p, "!=") || p_is(p, "===") || p_is(p, "!==")) {
   3295	        int code = p_is(p, "==")     ? JS_OP_EQ
   3296	                   : p_is(p, "!=")   ? JS_OP_NEQ
   3297	                   : p_is(p, "===")  ? JS_OP_SEQ
   3298	                                     : JS_OP_SNEQ;
   3299	        p_advance(p);
   3300	        l = p_bin_make(p, code, l, p_rel(p));
   3301	    }
  ```

- **L3317–3320** · `while` · 4 行 · 嵌套0 · 函数 `p_band`

  ```c
   3317	    while (p_is(p, "&")) {
   3318	        p_advance(p);
   3319	        l = p_bin_make(p, JS_OP_BAND, l, p_eq(p));
   3320	    }
  ```

- **L3336–3339** · `while` · 4 行 · 嵌套0 · 函数 `p_bxor`

  ```c
   3336	    while (p_is(p, "^")) {
   3337	        p_advance(p);
   3338	        l = p_bin_make(p, JS_OP_BXOR, l, p_band(p));
   3339	    }
  ```

- **L3355–3358** · `while` · 4 行 · 嵌套0 · 函数 `p_bor`

  ```c
   3355	    while (p_is(p, "|")) {
   3356	        p_advance(p);
   3357	        l = p_bin_make(p, JS_OP_BOR, l, p_bxor(p));
   3358	    }
  ```

- **L3374–3377** · `while` · 4 行 · 嵌套0 · 函数 `p_and`

  ```c
   3374	    while (p_is(p, "&&")) {
   3375	        p_advance(p);
   3376	        l = p_bin_make(p, JS_OP_AND, l, p_bor(p));
   3377	    }
  ```

- **L3393–3396** · `while` · 4 行 · 嵌套0 · 函数 `p_or`

  ```c
   3393	    while (p_is(p, "||")) {
   3394	        p_advance(p);
   3395	        l = p_bin_make(p, JS_OP_OR, l, p_and(p));
   3396	    }
  ```

- **L3513–3516** · `while` · 4 行 · 嵌套0 · 函数 `p_expr`

  ```c
   3513	        while (p_is(p, ",")) {
   3514	            p_advance(p);
   3515	            js_node_add(p->js, seq, p_assignment(p));
   3516	        }
  ```

- **L3538–3553** · `for` · 16 行 · 嵌套0 · 函数 `p_var_decl` ⚠ 无界循环

  ```c
   3538	    for (;;) {
   3539	        JsNode *one = p_node(p, JS_N_ASSIGN);
   3540	        one->op = JS_OP_SET;
   3541	        js_node_add(p->js, one, p_binding_target(p));
   3542	        if (p_is(p, "=")) {
   3543	            p_advance(p);
   3544	            js_node_add(p->js, one, p_assignment(p));
   3545	        } else {
   3546	            js_node_add(p->js, one, NULL);
   3547	        }
   3548	        js_node_add(p->js, decl, one);
   3549	        if (p_is(p, ","))
   3550	            p_advance(p);
   3551	        else
   3552	            break;
   3553	    }
  ```

- **L3569–3573** · `while` · 5 行 · 嵌套0 · 函数 `p_block`

  ```c
   3569	    while (!p_is(p, "}")) {
   3570	        if (p_cur(p)->type == T_EOF)
   3571	            js_error(p->js, p_line(p), "unexpected end of input in block");
   3572	        js_node_add(p->js, blk, p_statement(p));
   3573	    }
  ```

- **L3711–3731** · `while` · 21 行 · 嵌套0 · 函数 `p_switch`

  ```c
   3711	    while (!p_is(p, "}")) {
   3712	        JsNode *clause = p_node(p, JS_N_BLOCK);
   3713	        if (p_is_ident(p, "case")) {
   3714	            p_advance(p);
   3715	            js_node_add(p->js, clause, p_expr(p));
   3716	            p_expect(p, ":");
   3717	        } else if (p_is_ident(p, "default")) {
   3718	            p_advance(p);
   3719	            js_node_add(p->js, clause, NULL);
   3720	            p_expect(p, ":");
   3721	        } else {
   3722	            js_error(p->js, p_line(p), "'case' or 'default' expected");
   3723	            break;
   3724	        }
   3725	        while (!p_is(p, "}") && !p_is_ident(p, "case") && !p_is_ident(p, "default")) {
   3726	            if (p_cur(p)->type == T_EOF)
   3727	                js_error(p->js, p_line(p), "unexpected end of input in switch");
   3728	            js_node_add(p->js, clause, p_statement(p));
   3729	        }
   3730	        js_node_add(p->js, sw, clause);
   3731	    }
  ```

- **L3725–3729** · `while` · 5 行 · 嵌套1 · 函数 `p_switch`

  ```c
   3725	        while (!p_is(p, "}") && !p_is_ident(p, "case") && !p_is_ident(p, "default")) {
   3726	            if (p_cur(p)->type == T_EOF)
   3727	                js_error(p->js, p_line(p), "unexpected end of input in switch");
   3728	            js_node_add(p->js, clause, p_statement(p));
   3729	        }
  ```

- **L3788–3805** · `while` · 18 行 · 嵌套0 · 函数 `p_export_list`

  ```c
   3788	    while (!p_is(p, "}")) {
   3789	        JsNode *pair = p_node(p, JS_N_ASSIGN);
   3790	        JsNode *exported = p_node(p, JS_N_IDENT);
   3791	        pair->str = p_cur(p)->text; /* local name */
   3792	        exported->str = p_cur(p)->text;
   3793	        p_advance(p);
   3794	        if (p_is_ident(p, "as")) {
   3795	            p_advance(p);
   3796	            exported->str = p_cur(p)->text; /* exported as this name */
   3797	            p_advance(p);
   3798	        }
   3799	        js_node_add(p->js, pair, exported);
   3800	        js_node_add(p->js, list, pair);
   3801	        if (p_is(p, ","))
   3802	            p_advance(p);
   3803	        else
   3804	            break;
   3805	    }
  ```

- **L3946–3964** · `while` · 19 行 · 嵌套0 · 函数 `p_import_named`

  ```c
   3946	    while (!p_is(p, "}")) {
   3947	        JsNode *pair = p_node(p, JS_N_ASSIGN);
   3948	        JsNode *imported = p_node(p, JS_N_IDENT);
   3949	        pair->op = 0;
   3950	        imported->str = p_cur(p)->text; /* imported (source) name */
   3951	        pair->str = p_cur(p)->text;     /* local binding name */
   3952	        p_advance(p);
   3953	        if (p_is_ident(p, "as")) {
   3954	            p_advance(p);
   3955	            pair->str = p_cur(p)->text;
   3956	            p_advance(p);
   3957	        }
   3958	        js_node_add(p->js, pair, imported);
   3959	        js_node_add(p->js, list, pair);
   3960	        if (p_is(p, ","))
   3961	            p_advance(p);
   3962	        else
   3963	            break;
   3964	    }
  ```

- **L4399–4400** · `while` · 2 行 · 嵌套0 · 函数 `parse_common`

  ```c
   4399	    while (p_cur(&p)->type != T_EOF)
   4400	        js_node_add(js, prog, p_statement(&p));
  ```

#### `src/js/hpe_js_regex.c`（26 个）

- **L174–178** · `for` · 5 行 · 嵌套0 · 函数 `re_utf8`

  ```c
    174	    for (k = 1; k <= extra; k++) {
    175	        if (i + (size_t)k >= rp->len)
    176	            break;
    177	        cp = (cp << 6) | (s[i + (size_t)k] & 0x3FU);
    178	    }
  ```

- **L199–212** · `for` · 14 行 · 嵌套0 · 函数 `re_hex`

  ```c
    199	    for (k = 0; k < digits && rp->i < rp->len; k++) {
    200	        char h = rp->p[rp->i];
    201	        int d = 0;
    202	        if (h >= '0' && h <= '9')
    203	            d = h - '0';
    204	        else if (h >= 'a' && h <= 'f')
    205	            d = h - 'a' + 10;
    206	        else if (h >= 'A' && h <= 'F')
    207	            d = h - 'A' + 10;
    208	        else
    209	            break;
    210	        v = v * 16 + (uint32_t)d;
    211	        rp->i++;
    212	    }
  ```

- **L271–272** · `while` · 2 行 · 嵌套0 · 函数 `re_add_unicode_class`

  ```c
    271	    while (rp->i < rp->len && rp->p[rp->i] != '}')
    272	        rp->i++;
  ```

- **L276–282** · `for` · 7 行 · 嵌套0 · 函数 `re_add_unicode_class`

  ```c
    276	    for (k = 0; k < sizeof(re_uni_spans) / sizeof(re_uni_spans[0]); k++) {
    277	        const ReUniSpan *sp = &re_uni_spans[k];
    278	        if (strlen(sp->name) != n || strncmp(sp->name, rp->p + start, n) != 0)
    279	            continue;
    280	        re_add_range(cls, sp->lo, sp->hi);
    281	        hit = 1;
    282	    }
  ```

- **L414–438** · `while` · 25 行 · 嵌套0 · 函数 `re_parse_class`

  ```c
    414	    while (rp->i < rp->len && rp->p[rp->i] != ']') {
    415	        uint32_t lo = 0, hi = 0;
    416	        int is_class_escape = 0;
    417	        if (rp->p[rp->i] == '\\') {
    418	            rp->i++;
    419	            is_class_escape = re_escape(rp, cls, &lo);
    420	            if (is_class_escape)
    421	                continue;
    422	        } else {
    423	            lo = re_utf8(rp);
    424	        }
    425	        if (rp->i + 1 < rp->len && rp->p[rp->i] == '-' && rp->p[rp->i + 1] != ']') {
    426	            rp->i++;
    427	            if (rp->p[rp->i] == '\\') {
    428	                rp->i++;
    429	                if (re_escape(rp, cls, &hi))
    430	                    hi = lo;
    431	            } else {
    432	                hi = re_utf8(rp);
    433	            }
    434	        } else {
    435	            hi = lo;
    436	        }
    437	        re_add_range(cls, lo, hi);
    438	    }
  ```

- **L479–480** · `while` · 2 行 · 嵌套0 · 函数 `re_parse_braces`

  ```c
    479	    while (rp->i < rp->len && re_isdigit(rp->p[rp->i]))
    480	        lo = lo * 10 + (rp->p[rp->i++] - '0');
  ```

- **L486–487** · `while` · 2 行 · 嵌套0 · 函数 `re_parse_braces`

  ```c
    486	            while (rp->i < rp->len && re_isdigit(rp->p[rp->i]))
    487	                hi = hi * 10 + (rp->p[rp->i++] - '0');
  ```

- **L554–555** · `while` · 2 行 · 嵌套0 · 函数 `re_parse_group_header`

  ```c
    554	        while (rp->i < rp->len && rp->p[rp->i] != '>')
    555	            rp->i++;
  ```

- **L579–582** · `for` · 4 行 · 嵌套0 · 函数 `re_group_name`

  ```c
    579	    for (i = 1; i <= rp->ngroups - 1; i++)
    580	        if (rp->names[i] && strlen(rp->names[i]) == h->name_len &&
    581	            !strncmp(rp->names[i], h->name, h->name_len))
    582	            js_error(rp->js, 0, "duplicate capture group name");
  ```

- **L657–658** · `while` · 2 行 · 嵌套0 · 函数 `re_parse_backslash_atom`

  ```c
    657	        while (rp->i < rp->len && re_isdigit(rp->p[rp->i]))
    658	            ref = ref * 10 + (rp->p[rp->i++] - '0');
  ```

- **L669–670** · `for` · 2 行 · 嵌套0 · 函数 `re_parse_backslash_atom`

  ```c
    669	        for (k = 0; k < tmp.nr; k++)
    670	            n->ranges[k] = tmp.ranges[k];
  ```

- **L754–786** · `while` · 33 行 · 嵌套0 · 函数 `re_parse_seq` ⚠ 长体33行

  ```c
    754	    while (rp->i < rp->len && rp->p[rp->i] != '|' && rp->p[rp->i] != ')') {
    755	        ReNode *atom = re_parse_atom(rp);
    756	        char q = rp->i < rp->len ? rp->p[rp->i] : '\0';
    757	        int min = -1, max = -1;
    758	        if (q == '*') {
    759	            min = 0;
    760	            max = RE_INF;
    761	            rp->i++;
    762	        } else if (q == '+') {
    763	            min = 1;
    764	            max = RE_INF;
    765	            rp->i++;
    766	        } else if (q == '?') {
    767	            min = 0;
    768	            max = 1;
    769	            rp->i++;
    770	        } else if (q == '{') {
    771	            if (!re_parse_braces(rp, &min, &max))
    772	                min = max = -1;
    773	        }
    774	        if (min >= 0) {
    775	            ReNode *rep = re_new(rp, RE_REP);
    776	            rep->child = atom;
    777	            rep->min = min;
    778	            rep->max = max;
    779	            if (rp->i < rp->len && rp->p[rp->i] == '?') {
    780	                rep->greedy = 0;
    781	                rp->i++;
    782	            }
    783	            atom = rep;
    784	        }
    785	        re_add(rp, seq, atom);
    786	    }
  ```

- **L805–808** · `while` · 4 行 · 嵌套0 · 函数 `re_parse_alt`

  ```c
    805	        while (rp->i < rp->len && rp->p[rp->i] == '|') {
    806	            rp->i++;
    807	            re_add(rp, alt, re_parse_seq(rp));
    808	        }
  ```

- **L934–940** · `for` · 7 行 · 嵌套0 · 函数 `re_decode_at`

  ```c
    934	    for (k = 1; k <= extra; k++) {
    935	        if (pos + (size_t)k >= len) {
    936	            *out = cp;
    937	            return k;
    938	        }
    939	        cp = (cp << 6) | (u[k] & 0x3FU);
    940	    }
  ```

- **L962–963** · `while` · 2 行 · 嵌套0 · 函数 `re_prev_cp`

  ```c
    962	    while (i > 0 && ((unsigned char)s[i] & 0xC0) == 0x80)
    963	        i--;
  ```

- **L1012–1024** · `for` · 13 行 · 嵌套0 · 函数 `re_single`

  ```c
   1012	        for (k = 0; k < n->nr; k++) {
   1013	            if (cp >= n->ranges[k].lo && cp <= n->ranges[k].hi) {
   1014	                hit = 1;
   1015	                break;
   1016	            }
   1017	            if ((c->flags & 1) && cp < 0x80 && n->ranges[k].lo < 0x80 && n->ranges[k].hi < 0x80) {
   1018	                char a = re_lower((char)cp);
   1019	                if (a >= (char)n->ranges[k].lo && a <= (char)n->ranges[k].hi) {
   1020	                    hit = 1;
   1021	                    break;
   1022	                }
   1023	            }
   1024	        }
  ```

- **L1217–1224** · `while` · 8 行 · 嵌套0 · 函数 `re_rep_simple`

  ```c
   1217	    while (count < rep->max && i < c->len) {
   1218	        int adv = 0;
   1219	        if (!re_single(sub, c, i, &adv))
   1220	            break;
   1221	        i += (size_t)adv;
   1222	        count++;
   1223	        stops[count] = i;
   1224	    }
  ```

- **L1228–1230** · `for` · 3 行 · 嵌套0 · 函数 `re_rep_simple`

  ```c
   1228	            for (n = count; n >= rep->min; n--)
   1229	                if (re_cont(k, c, stops[n])) {
   1230	                    ok = 1;
  ```

- **L1234–1236** · `for` · 3 行 · 嵌套0 · 函数 `re_rep_simple`

  ```c
   1234	            for (n = rep->min; n <= count; n++)
   1235	                if (re_cont(k, c, stops[n])) {
   1236	                    ok = 1;
  ```

- **L1266–1274** · `for` · 9 行 · 嵌套0 · 函数 `re_backref`

  ```c
   1266	    for (i = 0; i < sl; i++) {
   1267	        char a = c->s[s + (int)i], b = c->s[pos + i];
   1268	        if ((c->flags & 1) && (unsigned char)a < 0x80 && (unsigned char)b < 0x80) {
   1269	            a = re_lower(a);
   1270	            b = re_lower(b);
   1271	        }
   1272	        if (a != b)
   1273	            return 0;
   1274	    }
  ```

- **L1304–1312** · `for` · 9 行 · 嵌套0 · 函数 `re_assert`

  ```c
   1304	        for (start = 0; start <= pos; start++) {
   1305	            ReK e = {0};
   1306	            re_k_init(&e, K_END, NULL);
   1307	            e.target = (int)pos;
   1308	            if (re_node(n->child, &e, c, start)) {
   1309	                hit = 1;
   1310	                break;
   1311	            }
   1312	        }
  ```

- **L1358–1360** · `for` · 3 行 · 嵌套0 · 函数 `re_run_alt`

  ```c
   1358	    for (i = 0; i < n->n; i++)
   1359	        if (re_node(n->kids[i], k, c, pos))
   1360	            return 1;
  ```

- **L1612–1625** · `for` · 14 行 · 嵌套0 · 函数 `hpe_regex_set_flags`

  ```c
   1612	    for (p = flags; *p; p++) {
   1613	        if (*p == 'i')
   1614	            re->flags |= 1;
   1615	        else if (*p == 'm')
   1616	            re->flags |= 2;
   1617	        else if (*p == 's')
   1618	            re->flags |= 4;
   1619	        else if (*p == 'u')
   1620	            re->flags |= 8;
   1621	        else if (*p == 'y')
   1622	            re->flags |= 16;
   1623	        else if (*p == 'd')
   1624	            re->flags |= 32;
   1625	    }
  ```

- **L1656–1657** · `for` · 2 行 · 嵌套0 · 函数 `hpe_regex_compile`

  ```c
   1656	        for (i = 1; i <= rp.ngroups && i <= RE_MAX_GROUPS; i++)
   1657	            re->names[i] = rp.names[i] ? rp.names[i] : "";
  ```

- **L1700–1701** · `for` · 2 行 · 嵌套0 · 函数 `re_try_at`

  ```c
   1700	    for (i = 0; i < c->ncaps; i++)
   1701	        c->caps[i] = -1;
  ```

- **L1756–1767** · `for` · 12 行 · 嵌套0 · 函数 `hpe_regex_search`

  ```c
   1756	    for (pos = (size_t)start; pos <= c.len; pos++) {
   1757	        int m = re_try_at(re, &c, pos);
   1758	        if (m >= 0)
   1759	            return m;
   1760	        /* sticky: only the offset given by `start` is ever tried */
   1761	        if (re->flags & 16)
   1762	            break;
   1763	        /* a top-level ^ can only ever match at offset 0 (or after a newline) */
   1764	        if (!(re->flags & 2) && re->root->type == RE_SEQ && re->root->n > 0 &&
   1765	            re->root->kids[0]->type == RE_BOL && pos > 0)
   1766	            break;
   1767	    }
  ```

#### `src/js/hpe_js_selection.c`（6 个）

- **L84–88** · `for` · 5 行 · 嵌套0 · 函数 `node_index`

  ```c
     84	    for (c = root->first_child; c; c = c->next_sibling) {
     85	        idx = node_index(c, target, counter);
     86	        if (idx >= 0)
     87	            return idx;
     88	    }
  ```

- **L138–139** · `for` · 2 行 · 嵌套0 · 函数 `walk_text_node`

  ```c
    138	    for (i = from; i < to && w->len + 1 < w->cap; i++)
    139	        w->out[w->len++] = s[i];
  ```

- **L155–156** · `for` · 2 行 · 嵌套0 · 函数 `walk_text`

  ```c
    155	    for (c = n->first_child; c; c = c->next_sibling)
    156	        walk_text(w, c);
  ```

- **L300–302** · `for` · 3 行 · 嵌套0 · 函数 `range_select_contents`

  ```c
    300	        for (c = n->first_child; c; c = c->next_sibling)
    301	            if (c->type == HPE_NODE_TEXT)
    302	                last = c;
  ```

- **L346–347** · `for` · 2 行 · 嵌套0 · 函数 `range_delete_text`

  ```c
    346	        for (i = 0; i < ao && i < len && ln + 1 < sizeof(left); i++)
    347	            left[ln++] = s[i];
  ```

- **L349–350** · `for` · 2 行 · 嵌套0 · 函数 `range_delete_text`

  ```c
    349	        for (i = bo; i < len && rn + 1 < sizeof(right); i++)
    350	            right[rn++] = s[i];
  ```

#### `src/js/hpe_js_symbol.c`（1 个）

- **L431–435** · `for` · 5 行 · 嵌套0 · 函数 `hpe_js_symbol_install`

  ```c
    431	    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
    432	        char buf[40] = {0};
    433	        snprintf(buf, sizeof(buf), "Symbol.%s", names[i]);
    434	        js_obj_set(js, ctor, names[i], js_symbol_well_known(js, buf));
    435	    }
  ```

#### `src/js/hpe_js_timers.c`（3 个）

- **L56–58** · `for` · 3 行 · 嵌套0 · 函数 `timer_by_id`

  ```c
     56	    for (i = 0; i < js->timer_count; i++)
     57	        if (js->timers[i].id == id)
     58	            return &js->timers[i];
  ```

- **L232–242** · `for` · 11 行 · 嵌套0 · 函数 `timer_pick`

  ```c
    232	    for (i = 0; i < js->timer_count; i++) {
    233	        JsTimer *t = &js->timers[i];
    234	        if (t->seq > limit)
    235	            continue;
    236	        if (t->is_raf) {
    237	            *index = i;
    238	            return 1;
    239	        }
    240	        if (t->due <= now && (best < 0 || t->due < js->timers[best].due))
    241	            best = i;
    242	    }
  ```

- **L335–338** · `while` · 4 行 · 嵌套0 · 函数 `hpe_js_run_timers`

  ```c
    335	    while (ran < HPE_TIMER_MAX_PER_PUMP && timer_pick(js, now, limit, &idx)) {
    336	        if (timer_run_one(js, idx, now))
    337	            ran++;
    338	    }
  ```

#### `src/js/hpe_js_traversal.c`（10 个）

- **L143–145** · `for` · 3 行 · 嵌套0 · 函数 `tree_next`

  ```c
    143	    for (n = cur; n && n != root; n = n->parent)
    144	        if (n->next_sibling)
    145	            return n->next_sibling;
  ```

- **L165–169** · `for` · 5 行 · 嵌套0 · 函数 `prev_sibling`

  ```c
    165	    for (c = n->parent->first_child; c; c = c->next_sibling) {
    166	        if (c == n)
    167	            return prev;
    168	        prev = c;
    169	    }
  ```

- **L191–192** · `while` · 2 行 · 嵌套0 · 函数 `tree_prev`

  ```c
    191	    while (s->last_child)
    192	        s = s->last_child;
  ```

- **L209–211** · `for` · 3 行 · 嵌套0 · 函数 `is_under`

  ```c
    209	    for (p = n; p; p = p->parent)
    210	        if (p == anc)
    211	            return 1;
  ```

- **L228–230** · `for` · 3 行 · 嵌套0 · 函数 `skip_subtree`

  ```c
    228	    for (p = n; p && p != root; p = p->parent)
    229	        if (p->next_sibling)
    230	            return p->next_sibling;
  ```

- **L254–270** · `while` · 17 行 · 嵌套0 · 函数 `scan_visible`

  ```c
    254	    while (guard++ < 100000) {
    255	        HpeDomNode *n = dir > 0 ? tree_next(root, cur) : tree_prev(root, cur);
    256	        int reject = 0;
    257	        if (!n)
    258	            return NULL;
    259	        cur = n;
    260	        if (node_accept(js, self, n, &reject))
    261	            return n;
    262	        if (dir > 0 && reject) {
    263	            HpeDomNode *skip = skip_subtree(root, n);
    264	            if (!skip)
    265	                return NULL;
    266	            cur = tree_prev(root, skip);
    267	            if (!cur)
    268	                return NULL;
    269	        }
    270	    }
  ```

- **L291–297** · `while` · 7 行 · 嵌套0 · 函数 `ancestor_visible`

  ```c
    291	    while (p) {
    292	        if (node_accept(js, self, p, &reject))
    293	            return p;
    294	        if (p == root)
    295	            return NULL;
    296	        p = p->parent;
    297	    }
  ```

- **L344–352** · `while` · 9 行 · 嵌套0 · 函数 `last_child_visible`

  ```c
    344	    while (guard++ < 100000) {
    345	        HpeDomNode *nx = tree_next(root, n);
    346	        int reject = 0;
    347	        if (!nx || !is_under(nx, cur))
    348	            break;
    349	        n = nx;
    350	        if (node_accept(js, self, n, &reject))
    351	            last = n;
    352	    }
  ```

- **L376–386** · `while` · 11 行 · 嵌套0 · 函数 `sibling_visible`

  ```c
    376	    while (guard++ < 100000) {
    377	        HpeDomNode *nx = dir > 0 ? tree_next(root, n) : tree_prev(root, n);
    378	        int reject = 0;
    379	        if (!nx)
    380	            return NULL;
    381	        n = nx;
    382	        if (n->parent == cur->parent && node_accept(js, self, n, &reject))
    383	            return n;
    384	        if (!is_under(n, cur->parent))
    385	            return NULL;
    386	    }
  ```

- **L403–405** · `for` · 3 行 · 嵌套0 · 函数 `install_methods`

  ```c
    403	    for (i = 0; defs[i].name; i++)
    404	        js_obj_set(js, o, defs[i].name,
    405	                   js_objval(js_native_new(js, fn, (void *)(intptr_t)defs[i].code)));
  ```

#### `src/js/hpe_js_value.c`（23 个）

- **L72–80** · `while` · 9 行 · 嵌套0 · 函数 `gc_free_pop`

  ```c
     72	    while (*pp) {
     73	        JsChunkHdr *h = *pp;
     74	        void **nextp = (void **)((char *)(h + 1));
     75	        if (h->size >= size) {
     76	            *pp = (JsChunkHdr *)*nextp;
     77	            return h;
     78	        }
     79	        pp = (JsChunkHdr **)nextp;
     80	    }
  ```

- **L371–375** · `for` · 5 行 · 嵌套0 · 函数 `js_func_new`

  ```c
    371	        for (i = 0; i < params->kid_count; i++) {
    372	            if (params->kids[i] && params->kids[i]->kind == JS_N_PAT_REST)
    373	                break;
    374	            n++;
    375	        }
  ```

- **L516–519** · `for` · 4 行 · 嵌套0 · 函数 `js_obj_own_prop`

  ```c
    516	    for (i = 0; i < obj->prop_count; i++) {
    517	        if (obj->props[i].key[0] == key[0] && strcmp(obj->props[i].key, key) == 0)
    518	            return &obj->props[i];
    519	    }
  ```

- **L537–542** · `while` · 6 行 · 嵌套0 · 函数 `js_obj_find_prop`

  ```c
    537	    while (o && depth++ < 100) {
    538	        JsProp *p = js_obj_own_prop(o, key);
    539	        if (p)
    540	            return p;
    541	        o = o->proto;
    542	    }
  ```

- **L589–590** · `while` · 2 行 · 嵌套0 · 函数 `obj_add_prop`

  ```c
    589	        while (ncap < (size_t)obj->prop_count + 1)
    590	            ncap *= 2;
  ```

- **L667–677** · `for` · 11 行 · 嵌套0 · 函数 `js_obj_delete`

  ```c
    667	    for (i = 0; i < obj->prop_count; i++) {
    668	        if (!strcmp(obj->props[i].key, key)) {
    669	            /* sealed / frozen objects keep their own properties non-configurable */
    670	            if ((int)obj->num_val & 1)
    671	                return 0;
    672	            memmove(&obj->props[i], &obj->props[i + 1],
    673	                    (size_t)(obj->prop_count - i - 1) * sizeof(JsProp));
    674	            obj->prop_count--;
    675	            return 1;
    676	        }
    677	    }
  ```

- **L719–723** · `for` · 5 行 · 嵌套0 · 函数 `js_obj_own_keys`

  ```c
    719	    for (i = 0; i < obj->prop_count; i++) {
    720	        if (!obj->props[i].enumerable || js_key_is_symbol(obj->props[i].key))
    721	            continue;
    722	        keys[n++] = obj->props[i].key;
    723	    }
  ```

- **L756–758** · `for` · 3 行 · 嵌套0 · 函数 `js_obj_own_symbols`

  ```c
    756	    for (i = 0; i < obj->prop_count; i++)
    757	        if (js_key_is_symbol(obj->props[i].key))
    758	            ids[n++] = strtoll(obj->props[i].key + 2, NULL, 10);
  ```

- **L817–821** · `while` · 5 行 · 嵌套0 · 函数 `js_iter_len`

  ```c
    817	        while (*s) {
    818	            uint32_t cp = 0;
    819	            s += hpe_utf8_next(s, &cp);
    820	            n++;
    821	        }
  ```

- **L1007–1011** · `while` · 5 行 · 嵌套0 · 函数 `js_iter_at`

  ```c
   1007	        while (k < i && *p) {
   1008	            uint32_t cp = 0;
   1009	            p += hpe_utf8_next(p, &cp);
   1010	            k++;
   1011	        }
  ```

- **L1101–1104** · `for` · 4 行 · 嵌套0 · 函数 `js_array_to_string`

  ```c
   1101	    for (i = 0; i < len; i++) {
   1102	        JsValue e = js_iter_at(js, v, i);
   1103	        total += strlen(e.t == JS_UNDEF || e.t == JS_NULL ? "" : js_to_string(js, e)) + 1;
   1104	    }
  ```

- **L1107–1119** · `for` · 13 行 · 嵌套0 · 函数 `js_array_to_string`

  ```c
   1107	    for (i = 0; i < len; i++) {
   1108	        JsValue e = js_iter_at(js, v, i);
   1109	        char *s = NULL;
   1110	        size_t sl = 0;
   1111	        if (e.t == JS_UNDEF || e.t == JS_NULL)
   1112	            continue;
   1113	        s = js_to_string(js, e);
   1114	        sl = strlen(s);
   1115	        if (p != out)
   1116	            *p++ = ',';
   1117	        memcpy(p, s, sl);
   1118	        p += sl;
   1119	    }
  ```

- **L1344–1353** · `for` · 10 行 · 嵌套0 · 函数 `parse_radix_prefix` ⚠ 无界循环

  ```c
   1344	    for (;;) {
   1345	        int d = 0;
   1346	        if (!(*q >= '0' && *q <= '9'))
   1347	            break;
   1348	        d = *q - '0';
   1349	        if (d >= base)
   1350	            break;
   1351	        v = v * (unsigned)base + (unsigned)d;
   1352	        q++;
   1353	    }
  ```

- **L1375–1379** · `while` · 5 行 · 嵌套0 · 函数 `parse_decimal_prefix`

  ```c
   1375	    while ((*p >= '0' && *p <= '9') || *p == '.') {
   1376	        if (n < sizeof(buf) - 1)
   1377	            buf[n++] = *p;
   1378	        p++;
   1379	    }
  ```

- **L1384–1385** · `while` · 2 行 · 嵌套0 · 函数 `parse_decimal_prefix`

  ```c
   1384	        while (*p >= '0' && *p <= '9' && n < sizeof(buf) - 1)
   1385	            buf[n++] = *p++;
  ```

- **L1409–1410** · `while` · 2 行 · 嵌套0 · 函数 `parse_number_prefix`

  ```c
   1409	    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
   1410	        p++;
  ```

- **L1492–1493** · `while` · 2 行 · 嵌套0 · 函数 `js_to_number`

  ```c
   1492	            while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
   1493	                p++;
  ```

- **L1844–1850** · `while` · 7 行 · 嵌套0 · 函数 `js_env_lookup`

  ```c
   1844	    while (env) {
   1845	        for (i = 0; i < env->var_count; i++) {
   1846	            if (env->vars[i].name[0] == name[0] && strcmp(env->vars[i].name, name) == 0)
   1847	                return &env->vars[i].val;
   1848	        }
   1849	        env = env->parent;
   1850	    }
  ```

- **L1845–1848** · `for` · 4 行 · 嵌套1 · 函数 `js_env_lookup`

  ```c
   1845	        for (i = 0; i < env->var_count; i++) {
   1846	            if (env->vars[i].name[0] == name[0] && strcmp(env->vars[i].name, name) == 0)
   1847	                return &env->vars[i].val;
   1848	        }
  ```

- **L1873–1878** · `for` · 6 行 · 嵌套0 · 函数 `js_env_define`

  ```c
   1873	    for (i = 0; i < env->var_count; i++) {
   1874	        if (env->vars[i].name[0] == name[0] && strcmp(env->vars[i].name, name) == 0) {
   1875	            env->vars[i].val = v;
   1876	            return;
   1877	        }
   1878	    }
  ```

- **L1881–1882** · `while` · 2 行 · 嵌套0 · 函数 `js_env_define`

  ```c
   1881	        while (ncap < (size_t)env->var_count + 1)
   1882	            ncap *= 2;
  ```

- **L1911–1914** · `for` · 4 行 · 嵌套0 · 函数 `js_env_has_local`

  ```c
   1911	    for (i = 0; i < env->var_count; i++) {
   1912	        if (env->vars[i].name[0] == name[0] && strcmp(env->vars[i].name, name) == 0)
   1913	            return 1;
   1914	    }
  ```

- **L1942–1943** · `while` · 2 行 · 嵌套0 · 函数 `js_env_this_env`

  ```c
   1942	    while (env && !env->has_this)
   1943	        env = env->parent;
  ```

