#include "func.h"

/* ==================== 전역 구조체 배열 및 매출 통계 배열 정의 ==================== */
Product     inventory[MAX_ITEMS];
int         item_count = 0;
long long   category_sales[MAX_CATEGORY]      = { 0, 0, 0, 0 };
long long   today_cat_sales[MAX_CATEGORY]     = { 0, 0, 0, 0 };
long long   last_week_cat_sales[MAX_CATEGORY] = { 132000, 108000, 74000, 86000 };
const char* category_names[MAX_CATEGORY]      = { "음료", "스낵", "생활용품", "신선식품" };

/* ==================================================================
 * [유틸리티 함수] 입력 버퍼 정리, 공백 포함 문자열 입력, 날짜 포맷
 * ================================================================== */
void clear_input_buffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

void read_line(char* buffer, int size) {
    if (fgets(buffer, size, stdin) != NULL) {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            buffer[len - 1] = '\0';
        } else {
            clear_input_buffer();
        }
    } else {
        buffer[0] = '\0';
    }

    /* 파일 구분자('|') 입력 시 데이터 파싱 오류 방지를 위해 '-'로 치환 */
    for (int i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] == '|') {
            buffer[i] = '-';
        }
    }
}

void pause_screen(void) {
    printf("\n>> 계속하려면 [Enter] 키를 누르세요...");
    clear_input_buffer();
}

int find_item_index_by_id(int id) {
    for (int i = 0; i < item_count; i++) {
        if (inventory[i].id == id) {
            return i;
        }
    }
    return -1;
}

void format_date_str(int offset_days, char* out, int size) {
    static const char* weekdays[7] = { "일", "월", "화", "수", "목", "금", "토" };
    time_t now = time(NULL) + (time_t)offset_days * 86400;
    struct tm* t = localtime(&now);
    if (t != NULL) {
        snprintf(out, (size_t)size, "%04d-%02d-%02d(%s)",
                 t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                 weekdays[t->tm_wday]);
    } else {
        snprintf(out, (size_t)size, "날짜정보없음");
    }
}

/* ==================================================================
 * [데이터 동기화 / 영속성 함수] 배열 집계 / 저장 / 불러오기 / 초기화
 * ================================================================== */
void sync_sales_arrays(void) {
    for (int c = 0; c < MAX_CATEGORY; c++) {
        category_sales[c]  = 0;
        today_cat_sales[c] = 0;
    }
    for (int i = 0; i < item_count; i++) {
        int cat = inventory[i].category;
        if (cat >= 0 && cat < MAX_CATEGORY) {
            category_sales[cat]  += (long long)inventory[i].sales_count * inventory[i].sell_price;
            today_cat_sales[cat] += (long long)inventory[i].today_sales_count * inventory[i].sell_price;
        }
    }
}

void save_data(void) {
    FILE* fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("[오류] 데이터 파일(%s)을 저장할 수 없습니다.\n", DATA_FILE);
        return;
    }

    /* 1행: 저번주 당일 카테고리별 기준 매출액 저장 */
    fprintf(fp, "LASTWEEK|%lld|%lld|%lld|%lld\n",
            last_week_cat_sales[0], last_week_cat_sales[1],
            last_week_cat_sales[2], last_week_cat_sales[3]);

    /* 2행 이후: 상품 구조체 배열 저장 (파이프 '|' 구분자 사용) */
    for (int i = 0; i < item_count; i++) {
        fprintf(fp, "ITEM|%d|%s|%d|%d|%d|%d|%d|%d|%d\n",
                inventory[i].id,
                inventory[i].name,
                inventory[i].category,
                inventory[i].cost_price,
                inventory[i].sell_price,
                inventory[i].stock,
                inventory[i].reorder_level,
                inventory[i].sales_count,
                inventory[i].today_sales_count);
    }

    fclose(fp);
}

int load_data(void) {
    FILE* fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        return 0; // 저장 파일이 없는 최초 실행
    }

    char line[300];
    item_count = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (strncmp(line, "LASTWEEK|", 9) == 0) {
            long long lw0, lw1, lw2, lw3;
            if (sscanf(line + 9, "%lld|%lld|%lld|%lld", &lw0, &lw1, &lw2, &lw3) == 4) {
                last_week_cat_sales[0] = lw0;
                last_week_cat_sales[1] = lw1;
                last_week_cat_sales[2] = lw2;
                last_week_cat_sales[3] = lw3;
            }
        } else if (strncmp(line, "ITEM|", 5) == 0 && item_count < MAX_ITEMS) {
            Product p;
            if (sscanf(line + 5, "%d|%59[^|]|%d|%d|%d|%d|%d|%d|%d",
                       &p.id, p.name, &p.category,
                       &p.cost_price, &p.sell_price,
                       &p.stock, &p.reorder_level,
                       &p.sales_count, &p.today_sales_count) == 9) {
                if (p.category >= 0 && p.category < MAX_CATEGORY) {
                    inventory[item_count++] = p;
                }
            }
        }
    }

    fclose(fp);

    if (item_count == 0) {
        return 0;
    }

    sync_sales_arrays();
    printf("====================================================================\n");
    printf(" [자동 로드 완료] '%s'에서 상품 %d종을 불러왔습니다.\n", DATA_FILE, item_count);
    printf("====================================================================\n");
    return 1;
}

/* 초기 30종 더미 데이터 세팅 (음료 8, 스낵 8, 생활용품 7, 신선식품 7 / 재주문 필요 7종 포함) */
void init_sample_data(void) {
    Product samples[30] = {
        /* [0] 음료 8종 */
        { 1001, "제주 삼다수 500ml",   0,  450, 1000, 34, 15, 148, 22 },
        { 1002, "아메리카노 캔 250ml", 0,  750, 1800,  5, 15, 195, 20 }, // 재주문 필요
        { 1003, "코카콜라 제로 355ml", 0,  800, 1900, 26, 12, 136, 14 },
        { 1004, "포카리스웨트 500ml",  0,  950, 2200, 19, 10,  92,  8 },
        { 1005, "바나나맛 우유 240ml", 0,  900, 1700,  4, 12, 162, 15 }, // 재주문 필요
        { 1006, "비타500 100ml",       0,  450, 1000, 42, 15, 114,  9 },
        { 1007, "몬스터 에너지 355ml", 0, 1150, 2300, 18,  8,  98,  6 },
        { 1008, "옥수수수염차 500ml",  0,  700, 1600, 22, 10,  68,  4 },

        /* [1] 스낵 8종 */
        { 2001, "포카칩 오리지널",     1,  900, 1700, 21, 10, 128, 12 },
        { 2002, "새우깡 90g",          1,  750, 1500, 28, 12, 140, 11 },
        { 2003, "홈런볼 초코",         1,  950, 1800,  3, 10, 118,  9 }, // 재주문 필요
        { 2004, "허니버터칩 60g",      1,  900, 1700, 16,  8,  84,  6 },
        { 2005, "꼬북칩 콘스프맛",     1,  900, 1700, 19, 10, 105,  8 },
        { 2006, "프링글스 오리지널",   1, 1800, 3300, 14,  6,  62,  3 },
        { 2007, "초코파이 12입",       1, 2900, 4800,  9,  5,  48,  2 },
        { 2008, "오징어땅콩 98g",      1,  850, 1600, 17,  8,  73,  4 },

        /* [2] 생활용품 7종 */
        { 3001, "물티슈 100매",        2,  800, 2000,  3,  8,  96,  7 }, // 재주문 필요
        { 3002, "각티슈 250매 3입",    2, 3200, 5900, 11,  6,  54,  3 },
        { 3003, "칫솔 4입 세트",       2, 2400, 4500, 14,  5,  42,  2 },
        { 3004, "치약 120g",           2, 1500, 2900, 18,  6,  61,  3 },
        { 3005, "건전지 AA 4입",       2, 2200, 4200,  2,  6,  49,  4 }, // 재주문 필요
        { 3006, "일회용 마스크 10매",  2, 1800, 3500, 25, 10,  77,  3 },
        { 3007, "휴대용 핸드워시",     2, 1600, 3200, 12,  5,  39,  2 },

        /* [3] 신선식품 7종 */
        { 4001, "친환경 우유 1L",      3, 1800, 3200, 14,  8, 124,  9 },
        { 4002, "참치마요 삼각김밥",   3,  700, 1400,  2, 10, 185, 16 }, // 재주문 필요
        { 4003, "에그마요 샌드위치",   3, 1500, 2800, 10,  6,  94,  7 },
        { 4004, "유정란 10구",         3, 2800, 4600,  8,  5,  66,  4 },
        { 4005, "국산 콩두부 300g",    3, 1100, 2100, 15,  6,  72,  4 },
        { 4006, "컵과일 방울토마토",   3, 1700, 3000,  3,  6,  58,  5 }, // 재주문 필요
        { 4007, "닭가슴살 샐러드",     3, 2700, 4900,  9,  5,  63,  5 }
    };

    /* 저번주 당일 기준 매출액 더미 (총 400,000원 -> 상승/하락 카테고리 비교 시연용) */
    last_week_cat_sales[0] = 132000; // 음료
    last_week_cat_sales[1] = 108000; // 스낵
    last_week_cat_sales[2] =  74000; // 생활용품
    last_week_cat_sales[3] =  86000; // 신선식품

    item_count = 30;
    for (int i = 0; i < item_count; i++) {
        inventory[i] = samples[i];
    }

    sync_sales_arrays();

    printf("====================================================================\n");
    printf(" [최초 실행] 초기 30종 더미 데이터 및 전주 기준 매출이 세팅되었습니다.\n");
    printf("====================================================================\n");
}

/* ==================================================================
 * [UI 메뉴 출력 함수] 일반 모드 vs 관리자 모드 완전 분리
 * ================================================================== */
void print_general_menu(void) {
    printf("\n+--------------------------------------------------------------+\n");
    printf("|      스마트 매장 재고 및 매출 관리 시스템 [일반 직원 모드]   |\n");
    printf("+--------------------------------------------------------------+\n");
    printf("|  1. 오늘 매출 & 전주 당일 비교 대시보드 (1페이지 통합)       |\n");
    printf("|  2. 상품 판매 및 출고 (POS)                                  |\n");
    printf("|  3. 판매 취소 및 환불 처리                                   |\n");
    printf("|  4. 전체 재고 현황 조회 (판매가 기준)                        |\n");
    printf("|  5. 상품 키워드 및 카테고리 탐색                             |\n");
    printf("|  6. 인기순위 버블 정렬 조회                                  |\n");
    printf("+--------------------------------------------------------------+\n");
    printf("|  9. [잠금] 관리자 모드 페이지 진입 (비밀번호 필요)           |\n");
    printf("|  0. 저장 후 프로그램 종료                                    |\n");
    printf("+--------------------------------------------------------------+\n");
    printf(" 메뉴 선택 (1~6, 관리자:9, 종료:0) >> ");
}

void print_admin_menu(void) {
    printf("\n================================================================\n");
    printf("   [ADMIN] 스마트 매장 시스템 관리자 전용 페이지 (인증 완료)   \n");
    printf("================================================================\n");
    printf("  1. 상품 신규 등록 및 추가 입고          (add_item)\n");
    printf("  2. 재고 재주문 경보 및 일괄 자동발주    (check_low_stock)\n");
    printf("  3. 상품 정보 수정 및 삭제 (CRUD)        (manage_item)\n");
    printf("  4. 전체 재고 상세 조회 (원가/마진율)    (print_all_admin)\n");
    printf("  5. 심화 매출/순이익 정산 및 시각화      (show_sales_report)\n");
    printf("  6. 저번주 당일 기준 매출액 수정         (edit_last_week_sales)\n");
    printf("  7. 초기 30종 더미 데이터로 리셋         (reset_to_dummy_data)\n");
    printf("  8. 시스템 구조 및 분할 파일 정보 열람   (show_system_info)\n");
    printf("----------------------------------------------------------------\n");
    printf("  0. 관리자 로그아웃 (일반 모드로 복귀)\n");
    printf("================================================================\n");
    printf(" [관리자 메뉴 선택] (1~8, 복귀:0) >> ");
}

/* ==================================================================
 * [일반 기능 1] 오늘 하루 매출 vs 저번주 당일 매출 비교 대시보드 (1페이지 통합)
 * ================================================================== */
void show_daily_dashboard(void) {
    char today_str[32], last_week_str[32];
    format_date_str(0, today_str, (int)sizeof(today_str));
    format_date_str(-7, last_week_str, (int)sizeof(last_week_str));

    sync_sales_arrays();

    long long today_total     = 0;
    long long last_week_total = 0;
    long long cum_total       = 0;
    int today_qty_total       = 0;
    int reorder_need_count    = 0;

    for (int c = 0; c < MAX_CATEGORY; c++) {
        today_total     += today_cat_sales[c];
        last_week_total += last_week_cat_sales[c];
        cum_total       += category_sales[c];
    }

    for (int i = 0; i < item_count; i++) {
        today_qty_total += inventory[i].today_sales_count;
        if (inventory[i].stock < inventory[i].reorder_level) {
            reorder_need_count++;
        }
    }

    long long diff = today_total - last_week_total;
    double change_rate = 0.0;
    if (last_week_total > 0) {
        change_rate = ((double)diff / (double)last_week_total) * 100.0;
    }

    const char* trend_mark = (diff > 0) ? "▲ 상승" : ((diff < 0) ? "▼ 하락" : "- 동일");

    /* 오늘 판매액 기준 TOP 5 추출 (원본 배열 보존을 위해 임시 복사 후 버블 정렬) */
    Product top[MAX_ITEMS];
    for (int i = 0; i < item_count; i++) {
        top[i] = inventory[i];
    }
    for (int i = 0; i < item_count - 1; i++) {
        for (int j = 0; j < item_count - 1 - i; j++) {
            long long rev_a = (long long)top[j].today_sales_count * top[j].sell_price;
            long long rev_b = (long long)top[j + 1].today_sales_count * top[j + 1].sell_price;
            if (rev_a < rev_b) {
                Product tmp = top[j];
                top[j] = top[j + 1];
                top[j + 1] = tmp;
            }
        }
    }

    /* ======================== 1페이지 통합 대시보드 출력 ======================== */
    printf("\n================================================================================\n");
    printf("  [통합 매출 비교 대시보드] 오늘: %s  vs  전주 당일: %s\n", today_str, last_week_str);
    printf("================================================================================\n");
    printf("  1) 오늘 하루 매출액 : %11lld 원  (당일 판매 %d건)\n", today_total, today_qty_total);
    printf("  2) 저번주 당일 매출 : %11lld 원\n", last_week_total);
    printf("  3) 전주 대비 증감액 : %+11lld 원  | 변화률: [%s %+.1f%%]\n", diff, trend_mark, change_rate);
    printf("  4) 매장 현황 요약   : 누적매출 %lld원 | 등록 %d종 | 재고 재주문 필요 %d종\n",
           cum_total, item_count, reorder_need_count);
    printf("--------------------------------------------------------------------------------\n");
    printf("  [카테고리별 오늘 vs 저번주 당일 비교 및 변화률]\n");
    printf("  %-10s | %11s | %11s | %11s | %10s | %s\n",
           "카테고리", "오늘 매출", "전주 당일", "증감액", "변화률", "오늘 비중");
    printf("  ----------------------------------------------------------------------------\n");

    for (int c = 0; c < MAX_CATEGORY; c++) {
        long long c_diff = today_cat_sales[c] - last_week_cat_sales[c];
        double c_rate = (last_week_cat_sales[c] > 0)
                        ? ((double)c_diff / (double)last_week_cat_sales[c]) * 100.0
                        : 0.0;
        double share = (today_total > 0)
                       ? ((double)today_cat_sales[c] / (double)today_total) * 100.0
                       : 0.0;
        const char* arrow = (c_diff > 0) ? "▲" : ((c_diff < 0) ? "▼" : "-");
        int bar_len = (int)(share / 5.0 + 0.5);

        printf("  %-10s | %9lld원 | %9lld원 | %+9lld원 | %s %+6.1f%% | ",
               category_names[c], today_cat_sales[c], last_week_cat_sales[c],
               c_diff, arrow, c_rate);
        for (int b = 0; b < bar_len; b++) {
            printf("#");
        }
        printf(" (%.1f%%)\n", share);
    }

    printf("--------------------------------------------------------------------------------\n");
    printf("  [오늘 최다 매출 상품 TOP 5]\n");
    int top_limit = (item_count < 5) ? item_count : 5;
    for (int i = 0; i < top_limit; i++) {
        long long rev = (long long)top[i].today_sales_count * top[i].sell_price;
        printf("   %d위. %-20s [%s] | 오늘 %2d개 판매 | 매출 %8lld원 | 잔여 %2d개\n",
               i + 1, top[i].name, category_names[top[i].category],
               top[i].today_sales_count, rev, top[i].stock);
    }
    if (reorder_need_count > 0) {
        printf("--------------------------------------------------------------------------------\n");
        printf("  [알림] 현재 재고 재주문 기준 미만 상품이 %d종 있습니다. (관리자 모드에서 발주)\n",
               reorder_need_count);
    }
    printf("================================================================================\n");
}

/* ==================================================================
 * [일반 기능 2] 상품 판매 및 출고 (POS)
 * ================================================================== */
void sell_item(void) {
    int id, index, sell_qty;

    printf("\n[2. 상품 판매 및 출고 (POS)]\n");
    printf("판매할 상품 품번(ID, 예: 1001) 입력: ");
    if (scanf("%d", &id) != 1) {
        printf("[오류] 숫자로 된 품번을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    index = find_item_index_by_id(id);
    if (index == -1) {
        printf("[오류] 품번 %d에 해당하는 상품이 존재하지 않습니다.\n", id);
        return;
    }

    printf(" -> 선택 상품: [%s] | 판매가: %d원 | 현재 재고: %d개\n",
           inventory[index].name, inventory[index].sell_price, inventory[index].stock);

    printf("판매(출고) 수량 입력: ");
    if (scanf("%d", &sell_qty) != 1 || sell_qty <= 0) {
        printf("[오류] 판매 수량은 1개 이상이어야 합니다.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    if (inventory[index].stock < sell_qty) {
        printf("[판매 불가] 재고가 부족합니다! (요청: %d개, 현재고: %d개)\n",
               sell_qty, inventory[index].stock);
        return;
    }

    inventory[index].stock             -= sell_qty;
    inventory[index].sales_count       += sell_qty;
    inventory[index].today_sales_count += sell_qty;

    long long total_price = (long long)sell_qty * inventory[index].sell_price;
    sync_sales_arrays();
    save_data();

    printf("[판매 완료] '%s' %d개 출고 (결제 금액: %lld원 / 남은 재고: %d개 / 자동 저장됨)\n",
           inventory[index].name, sell_qty, total_price, inventory[index].stock);

    if (inventory[index].stock < inventory[index].reorder_level) {
        printf(" * [재고 재주문 경보] '%s' 현재고(%d개)가 재고 재주문 기준(%d개) 미만입니다!\n",
               inventory[index].name, inventory[index].stock, inventory[index].reorder_level);
    }
}

/* ==================================================================
 * [일반 기능 3] 판매 취소 및 환불 처리
 * ================================================================== */
void refund_item(void) {
    int id, index, refund_qty;

    printf("\n[3. 판매 취소 및 환불 처리]\n");
    printf("환불할 상품 품번(ID) 입력: ");
    if (scanf("%d", &id) != 1) {
        printf("[오류] 숫자로 된 품번을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    index = find_item_index_by_id(id);
    if (index == -1) {
        printf("[오류] 품번 %d에 해당하는 상품이 없습니다.\n", id);
        return;
    }

    if (inventory[index].sales_count <= 0) {
        printf("[안내] '%s' 상품은 판매 이력이 없어 환불할 수 없습니다.\n", inventory[index].name);
        return;
    }

    printf(" -> 선택 상품: [%s] | 오늘 판매: %d개 | 누적 판매: %d개 | 판매가: %d원\n",
           inventory[index].name, inventory[index].today_sales_count,
           inventory[index].sales_count, inventory[index].sell_price);

    printf("환불할 수량 입력: ");
    if (scanf("%d", &refund_qty) != 1 || refund_qty <= 0 || refund_qty > inventory[index].sales_count) {
        printf("[오류] 환불 수량은 1개 이상, 누적 판매량(%d개) 이하이어야 합니다.\n",
               inventory[index].sales_count);
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    inventory[index].stock       += refund_qty;
    inventory[index].sales_count -= refund_qty;
    if (inventory[index].today_sales_count >= refund_qty) {
        inventory[index].today_sales_count -= refund_qty;
    } else {
        inventory[index].today_sales_count = 0;
    }

    long long refund_amount = (long long)refund_qty * inventory[index].sell_price;
    sync_sales_arrays();
    save_data();

    printf("[환불 완료] '%s' %d개 환불 (환불액: %lld원 / 복구 후 재고: %d개 / 자동 저장됨)\n",
           inventory[index].name, refund_qty, refund_amount, inventory[index].stock);
}

/* ==================================================================
 * [일반 기능 4] 전체 재고 현황 조회 (일반 직원용: 입고 원가 비노출)
 * ================================================================== */
void print_all(void) {
    printf("\n[4. 전체 재고 현황 조회 - 직원용 (총 %d종, 원가 비노출)]\n", item_count);
    if (item_count == 0) {
        printf(" -> 등록된 상품이 없습니다.\n");
        return;
    }

    printf("=========================================================================================\n");
    printf("%-6s | %-22s | %-8s | %8s | %6s | %8s | %6s | %-12s\n",
           "품번", "상품명", "카테고리", "판매가", "현재고", "재주문기준", "오늘판매", "재주문 상태");
    printf("-----------------------------------------------------------------------------------------\n");

    for (int i = 0; i < item_count; i++) {
        const char* status = (inventory[i].stock < inventory[i].reorder_level)
                             ? "재주문 필요!" : "정상";
        printf("%-6d | %-22s | %-8s | %7d원 | %5d개 | %7d개 | %6d개 | %-12s\n",
               inventory[i].id,
               inventory[i].name,
               category_names[inventory[i].category],
               inventory[i].sell_price,
               inventory[i].stock,
               inventory[i].reorder_level,
               inventory[i].today_sales_count,
               status);
    }
    printf("=========================================================================================\n");
}

/* ==================================================================
 * [일반 기능 5] 상품 키워드(strstr) 및 카테고리 탐색
 * ================================================================== */
void search_item(void) {
    int mode = 0;
    int found_count = 0;

    printf("\n[5. 상품 탐색]\n");
    printf("검색 방식 선택 (1: 상품명 키워드 검색, 2: 카테고리별 조회): ");
    if (scanf("%d", &mode) != 1 || (mode != 1 && mode != 2)) {
        printf("[오류] 1 또는 2를 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    if (mode == 1) {
        char keyword[NAME_LEN];
        printf("검색할 상품명 키워드 입력 (띄어쓰기 가능): ");
        read_line(keyword, NAME_LEN);

        if (strlen(keyword) == 0) {
            printf("[오류] 검색어를 입력해 주세요.\n");
            return;
        }

        printf("\n-------------------------------------------------------------------------------------\n");
        printf("%-6s | %-22s | %-8s | %8s | %6s | %8s | %-12s\n",
               "품번", "상품명", "카테고리", "판매가", "현재고", "재주문기준", "상태");
        printf("-------------------------------------------------------------------------------------\n");

        for (int i = 0; i < item_count; i++) {
            if (strstr(inventory[i].name, keyword) != NULL) {
                const char* status = (inventory[i].stock < inventory[i].reorder_level)
                                     ? "재주문 필요!" : "정상";
                printf("%-6d | %-22s | %-8s | %7d원 | %5d개 | %7d개 | %-12s\n",
                       inventory[i].id, inventory[i].name,
                       category_names[inventory[i].category],
                       inventory[i].sell_price, inventory[i].stock,
                       inventory[i].reorder_level, status);
                found_count++;
            }
        }
        printf("-------------------------------------------------------------------------------------\n");
        printf(" -> 키워드 '%s' 검색 결과: 총 %d건\n", keyword, found_count);
    } else {
        int target_cat;
        printf("조회할 카테고리 선택 (0:음료, 1:스낵, 2:생활용품, 3:신선식품): ");
        if (scanf("%d", &target_cat) != 1 || target_cat < 0 || target_cat >= MAX_CATEGORY) {
            printf("[오류] 0~3 사이의 번호를 입력하세요.\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();

        printf("\n[%s 카테고리 상품 목록]\n", category_names[target_cat]);
        printf("-------------------------------------------------------------------------------------\n");
        printf("%-6s | %-22s | %8s | %6s | %8s | %6s | %-12s\n",
               "품번", "상품명", "판매가", "현재고", "재주문기준", "오늘판매", "상태");
        printf("-------------------------------------------------------------------------------------\n");

        for (int i = 0; i < item_count; i++) {
            if (inventory[i].category == target_cat) {
                const char* status = (inventory[i].stock < inventory[i].reorder_level)
                                     ? "재주문 필요!" : "정상";
                printf("%-6d | %-22s | %7d원 | %5d개 | %7d개 | %6d개 | %-12s\n",
                       inventory[i].id, inventory[i].name,
                       inventory[i].sell_price, inventory[i].stock,
                       inventory[i].reorder_level, inventory[i].today_sales_count, status);
                found_count++;
            }
        }
        printf("-------------------------------------------------------------------------------------\n");
        printf(" -> 총 %d종의 상품이 조회되었습니다.\n", found_count);
    }
}

/* ==================================================================
 * [일반 기능 6] 인기순위 버블 정렬 조회 (원본 배열 순서 보존)
 * ================================================================== */
void sort_by_sales(void) {
    if (item_count == 0) {
        printf("\n -> 정렬할 상품 데이터가 없습니다.\n");
        return;
    }

    int mode = 1;
    printf("\n[6. 상품 인기순위 버블 정렬 조회]\n");
    printf("정렬 기준 선택 (1: 누적 판매량 기준, 2: 오늘 판매량 기준): ");
    if (scanf("%d", &mode) != 1 || (mode != 1 && mode != 2)) {
        mode = 1;
    }
    clear_input_buffer();

    Product sorted[MAX_ITEMS];
    for (int i = 0; i < item_count; i++) {
        sorted[i] = inventory[i];
    }

    /* 버블 정렬(Bubble Sort): 선택된 판매량 기준 내림차순 */
    for (int i = 0; i < item_count - 1; i++) {
        for (int j = 0; j < item_count - 1 - i; j++) {
            int val_a = (mode == 2) ? sorted[j].today_sales_count : sorted[j].sales_count;
            int val_b = (mode == 2) ? sorted[j + 1].today_sales_count : sorted[j + 1].sales_count;
            if (val_a < val_b) {
                Product temp = sorted[j];
                sorted[j] = sorted[j + 1];
                sorted[j + 1] = temp;
            }
        }
    }

    printf("\n[상품 인기순위 TOP %d (%s 기준 - 버블 정렬)]\n",
           item_count, (mode == 2) ? "오늘 판매량" : "누적 판매량");
    printf("===================================================================================\n");
    printf("%-4s | %-6s | %-22s | %-8s | %8s | %8s | %11s\n",
           "순위", "품번", "상품명", "카테고리", "오늘판매", "누적판매", "누적매출액");
    printf("-----------------------------------------------------------------------------------\n");

    for (int i = 0; i < item_count; i++) {
        long long item_rev = (long long)sorted[i].sales_count * sorted[i].sell_price;
        printf("%2d위 | %-6d | %-22s | %-8s | %6d개 | %6d개 | %10lld원\n",
               i + 1, sorted[i].id, sorted[i].name,
               category_names[sorted[i].category],
               sorted[i].today_sales_count, sorted[i].sales_count, item_rev);
    }
    printf("===================================================================================\n");
}

/* ==================================================================
 * [관리자 인증 및 전용 페이지 컨트롤러] 비밀번호: 0509
 * ================================================================== */
int authenticate_admin(void) {
    char pin[32];

    printf("\n================================================================\n");
    printf("  [접근 제한] 관리자 전용 페이지 인증이 필요합니다.\n");
    printf("================================================================\n");

    for (int tries = 1; tries <= MAX_PIN_TRIES; tries++) {
        printf(" 관리자 비밀번호 입력 (%d/%d회): ", tries, MAX_PIN_TRIES);
        read_line(pin, (int)sizeof(pin));

        if (strcmp(pin, ADMIN_PIN) == 0) {
            printf(" -> [인증 성공] 관리자 모드로 진입합니다.\n");
            return 1;
        }
        printf(" -> [인증 실패] 비밀번호가 일치하지 않습니다.\n");
    }

    printf(" -> [접근 차단] 비밀번호 %d회 오류로 일반 모드로 복귀합니다.\n", MAX_PIN_TRIES);
    return 0;
}

void run_admin_mode(void) {
    int choice = -1;

    while (1) {
        print_admin_menu();

        if (scanf("%d", &choice) != 1) {
            printf("\n[오류] 숫자만 입력해 주세요.\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();

        if (choice == 0) {
            printf("\n[관리자 로그아웃] 일반 직원 모드로 복귀합니다.\n");
            break;
        }

        switch (choice) {
            case 1:
                add_item();
                break;
            case 2:
                check_low_stock();
                break;
            case 3:
                manage_item();
                break;
            case 4:
                print_all_admin();
                break;
            case 5:
                show_sales_report();
                break;
            case 6:
                edit_last_week_sales();
                break;
            case 7:
                reset_to_dummy_data();
                break;
            case 8:
                show_system_info();
                break;
            default:
                printf("\n[경고] 관리자 메뉴 번호(0~8)를 정확히 입력해 주세요.\n");
                break;
        }

        pause_screen();
    }
}

/* ==================================================================
 * [관리자 기능 1] 상품 신규 등록 및 추가 입고
 * ================================================================== */
void add_item(void) {
    int id, index, add_qty;

    printf("\n[관리자 1. 상품 신규 등록 및 추가 입고]\n");
    printf("입고할 상품 품번(ID, 예: 1001) 입력: ");
    if (scanf("%d", &id) != 1 || id <= 0) {
        printf("[오류] 올바른 품번(양의 정수)을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    index = find_item_index_by_id(id);

    /* Case A: 기존 상품 추가 입고 */
    if (index != -1) {
        printf(" -> 기존 상품 확인: [%s] (현재 재고: %d개 / 재주문 기준: %d개)\n",
               inventory[index].name, inventory[index].stock, inventory[index].reorder_level);
        printf("추가 입고할 수량 입력: ");
        if (scanf("%d", &add_qty) != 1 || add_qty <= 0) {
            printf("[오류] 입고 수량은 1개 이상이어야 합니다.\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();

        inventory[index].stock += add_qty;
        save_data();
        printf("[입고 완료] '%s' 재고가 %d개로 증가했습니다. (자동 저장됨)\n",
               inventory[index].name, inventory[index].stock);
        return;
    }

    /* Case B: 신규 상품 등록 */
    if (item_count >= MAX_ITEMS) {
        printf("[경고] 최대 저장 가능한 상품 수(%d개)를 초과했습니다.\n", MAX_ITEMS);
        return;
    }

    Product new_item;
    new_item.id                = id;
    new_item.sales_count       = 0;
    new_item.today_sales_count = 0;

    printf("신규 상품명 입력 (띄어쓰기 가능): ");
    read_line(new_item.name, NAME_LEN);
    if (strlen(new_item.name) == 0) {
        printf("[오류] 상품명은 비워둘 수 없습니다.\n");
        return;
    }

    printf("카테고리 선택 (0:음료, 1:스낵, 2:생활용품, 3:신선식품): ");
    if (scanf("%d", &new_item.category) != 1 || new_item.category < 0 || new_item.category >= MAX_CATEGORY) {
        printf("[오류] 카테고리는 0~3 사이의 번호만 입력 가능합니다.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    printf("입고 원가(원) 입력: ");
    if (scanf("%d", &new_item.cost_price) != 1 || new_item.cost_price < 0) {
        printf("[오류] 올바른 원가를 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    printf("판매 단가(원) 입력: ");
    if (scanf("%d", &new_item.sell_price) != 1 || new_item.sell_price < new_item.cost_price) {
        printf("[오류] 판매 단가는 원가(%d원) 이상이어야 합니다.\n", new_item.cost_price);
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    printf("초기 입고 수량 입력: ");
    if (scanf("%d", &new_item.stock) != 1 || new_item.stock < 0) {
        printf("[오류] 올바른 초기 재고 수량을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    printf("재고 재주문 기준 수량 입력: ");
    if (scanf("%d", &new_item.reorder_level) != 1 || new_item.reorder_level < 0) {
        printf("[오류] 올바른 재고 재주문 기준 수량을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    inventory[item_count++] = new_item;
    save_data();

    printf("[등록 완료] 신규 상품 '%s'(품번: %d) 등록이 완료되었습니다. (자동 저장됨)\n",
           new_item.name, new_item.id);
}

/* ==================================================================
 * [관리자 기능 2] 재고 재주문 경보 및 일괄 자동발주
 * ================================================================== */
void check_low_stock(void) {
    int low_count = 0;
    char answer;

    printf("\n[관리자 2. 재고 재주문 경보 및 자동발주 시스템]\n");
    printf("-----------------------------------------------------------------------------\n");
    for (int i = 0; i < item_count; i++) {
        if (inventory[i].stock < inventory[i].reorder_level) {
            int shortage = inventory[i].reorder_level - inventory[i].stock;
            printf(" [재주문 경보] 품번:%d | %-20s | 현재고:%2d개 | 재주문기준:%2d개 (부족:%2d개)\n",
                   inventory[i].id, inventory[i].name,
                   inventory[i].stock, inventory[i].reorder_level, shortage);
            low_count++;
        }
    }
    printf("-----------------------------------------------------------------------------\n");

    if (low_count == 0) {
        printf(" -> 현재 재고 재주문이 필요한 상품이 없습니다. 모든 재고가 안정적입니다.\n");
        return;
    }

    printf(" -> 총 %d종의 상품이 재고 재주문 기준 미만입니다.\n", low_count);
    printf(" -> 재고 재주문 기준의 2배수 수량으로 일괄 자동 발주하시겠습니까? (Y/N): ");
    scanf(" %c", &answer);
    clear_input_buffer();

    if (answer == 'Y' || answer == 'y') {
        long long total_order_cost = 0;
        printf("\n[자동 발주 처리 결과]\n");
        for (int i = 0; i < item_count; i++) {
            if (inventory[i].stock < inventory[i].reorder_level) {
                int target_stock = inventory[i].reorder_level * 2;
                int order_qty    = target_stock - inventory[i].stock;
                inventory[i].stock += order_qty;
                total_order_cost   += (long long)order_qty * inventory[i].cost_price;

                printf(" * [%s] %d개 자동 발주 및 입고 완료 -> 현재 재고: %d개\n",
                       inventory[i].name, order_qty, inventory[i].stock);
            }
        }
        save_data();
        printf(" -> 총 발주 매입 원가: %lld원 (자동 저장됨)\n", total_order_cost);
    } else {
        printf(" -> 자동 발주를 취소했습니다.\n");
    }
}

/* ==================================================================
 * [관리자 기능 3] 상품 정보 수정 및 삭제 (CRUD)
 * ================================================================== */
void manage_item(void) {
    int id, index, action;

    printf("\n[관리자 3. 상품 정보 수정 및 삭제]\n");
    printf("대상 상품 품번(ID) 입력: ");
    if (scanf("%d", &id) != 1) {
        printf("[오류] 숫자로 된 품번을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    index = find_item_index_by_id(id);
    if (index == -1) {
        printf("[오류] 품번 %d에 해당하는 상품이 없습니다.\n", id);
        return;
    }

    printf(" -> 선택 상품: [%s] | 원가:%d원 | 판매가:%d원 | 재주문기준:%d개\n",
           inventory[index].name, inventory[index].cost_price,
           inventory[index].sell_price, inventory[index].reorder_level);
    printf("작업 선택 (1: 정보 수정, 2: 상품 삭제): ");
    if (scanf("%d", &action) != 1 || (action != 1 && action != 2)) {
        printf("[오류] 1 또는 2를 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    if (action == 1) {
        int field;
        printf("수정할 항목 (1: 상품명, 2: 원가/판매가, 3: 재고 재주문 기준): ");
        if (scanf("%d", &field) != 1 || field < 1 || field > 3) {
            printf("[오류] 1~3 사이의 번호를 입력하세요.\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();

        if (field == 1) {
            char new_name[NAME_LEN];
            printf("새 상품명 입력: ");
            read_line(new_name, NAME_LEN);
            if (strlen(new_name) == 0) {
                printf("[오류] 상품명은 비워둘 수 없습니다.\n");
                return;
            }
            strcpy(inventory[index].name, new_name);
        } else if (field == 2) {
            int new_cost, new_sell;
            printf("새 원가(원) 입력: ");
            if (scanf("%d", &new_cost) != 1 || new_cost < 0) {
                printf("[오류] 올바른 원가를 입력하세요.\n");
                clear_input_buffer();
                return;
            }
            clear_input_buffer();

            printf("새 판매가(원) 입력: ");
            if (scanf("%d", &new_sell) != 1 || new_sell < new_cost) {
                printf("[오류] 판매가는 원가 이상이어야 합니다.\n");
                clear_input_buffer();
                return;
            }
            clear_input_buffer();

            inventory[index].cost_price = new_cost;
            inventory[index].sell_price = new_sell;
            sync_sales_arrays();
        } else if (field == 3) {
            int new_reorder;
            printf("새 재고 재주문 기준 수량 입력: ");
            if (scanf("%d", &new_reorder) != 1 || new_reorder < 0) {
                printf("[오류] 올바른 수량을 입력하세요.\n");
                clear_input_buffer();
                return;
            }
            clear_input_buffer();
            inventory[index].reorder_level = new_reorder;
        }

        save_data();
        printf("[수정 완료] 상품 정보가 변경 및 자동 저장되었습니다.\n");
    } else {
        char confirm;
        printf("정말로 '%s'(품번:%d)을(를) 삭제하시겠습니까? (Y/N): ",
               inventory[index].name, inventory[index].id);
        scanf(" %c", &confirm);
        clear_input_buffer();

        if (confirm == 'Y' || confirm == 'y') {
            for (int i = index; i < item_count - 1; i++) {
                inventory[i] = inventory[i + 1];
            }
            item_count--;
            sync_sales_arrays();
            save_data();
            printf("[삭제 완료] 해당 상품이 삭제되었습니다. (자동 저장됨)\n");
        } else {
            printf(" -> 삭제를 취소했습니다.\n");
        }
    }
}

/* ==================================================================
 * [관리자 기능 4] 전체 재고 상세 조회 (원가/마진율 포함 - 관리자 전용)
 * ================================================================== */
void print_all_admin(void) {
    printf("\n[관리자 4. 전체 재고 상세 현황 (원가/마진율 포함 - 총 %d종)]\n", item_count);
    printf("====================================================================================================\n");
    printf("%-5s | %-20s | %-8s | %7s | %7s | %6s | %5s | %6s | %6s | %-10s\n",
           "품번", "상품명", "카테고리", "원가", "판매가", "마진율", "재고", "재주문", "누적판매", "상태");
    printf("----------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < item_count; i++) {
        double margin = (inventory[i].sell_price > 0)
                        ? ((double)(inventory[i].sell_price - inventory[i].cost_price)
                           / (double)inventory[i].sell_price) * 100.0
                        : 0.0;
        const char* status = (inventory[i].stock < inventory[i].reorder_level)
                             ? "재주문필요" : "정상";
        printf("%-5d | %-20s | %-8s | %6d원 | %6d원 | %5.1f%% | %4d개 | %5d개 | %6d개 | %-10s\n",
               inventory[i].id, inventory[i].name, category_names[inventory[i].category],
               inventory[i].cost_price, inventory[i].sell_price, margin,
               inventory[i].stock, inventory[i].reorder_level,
               inventory[i].sales_count, status);
    }
    printf("====================================================================================================\n");
}

/* ==================================================================
 * [관리자 기능 5] 심화 매출/순이익 정산 및 카테고리 시각화 리포트
 * ================================================================== */
void show_sales_report(void) {
    long long total_revenue     = 0;
    long long total_cost        = 0;
    long long net_profit        = 0;
    long long today_revenue     = 0;
    long long today_cost        = 0;
    long long stock_asset_value = 0;
    double    profit_margin     = 0.0;
    double    today_margin      = 0.0;

    sync_sales_arrays();

    for (int i = 0; i < item_count; i++) {
        total_revenue     += (long long)inventory[i].sales_count       * inventory[i].sell_price;
        total_cost        += (long long)inventory[i].sales_count       * inventory[i].cost_price;
        today_revenue     += (long long)inventory[i].today_sales_count * inventory[i].sell_price;
        today_cost        += (long long)inventory[i].today_sales_count * inventory[i].cost_price;
        stock_asset_value += (long long)inventory[i].stock             * inventory[i].cost_price;
    }

    net_profit = total_revenue - total_cost;
    if (total_revenue > 0) {
        profit_margin = ((double)net_profit / (double)total_revenue) * 100.0;
    }
    if (today_revenue > 0) {
        today_margin = ((double)(today_revenue - today_cost) / (double)today_revenue) * 100.0;
    }

    printf("\n[관리자 5. 스마트 매장 심화 재무 정산 및 시각화 리포트]\n");
    printf("====================================================================\n");
    printf(" [A] 누적 / 당일 재무 정산 요약\n");
    printf("--------------------------------------------------------------------\n");
    printf("  * 총 누적 매출액 (Gross Sales) : %12lld 원\n", total_revenue);
    printf("  * 총 누적 매출원가 (COGS)      : %12lld 원\n", total_cost);
    printf("  * 누적 순이익 (Net Profit)     : %12lld 원 (순이익률 %.2f%%)\n", net_profit, profit_margin);
    printf("  * 오늘 하루 매출 / 순이익      : %12lld 원 / %lld 원 (%.2f%%)\n",
           today_revenue, today_revenue - today_cost, today_margin);
    printf("  * 보유 재고 자산가치(원가기준) : %12lld 원\n", stock_asset_value);
    printf("====================================================================\n");
    printf(" [B] 카테고리 배열(category_sales[4]) 누적 매출 비중 시각화\n");
    printf("--------------------------------------------------------------------\n");

    int best_cat = 0;
    for (int c = 0; c < MAX_CATEGORY; c++) {
        double share = (total_revenue > 0)
                       ? ((double)category_sales[c] / (double)total_revenue) * 100.0
                       : 0.0;
        int bar_len = (int)(share / 5.0 + 0.5);

        printf("  * [%d] %-8s | %10lld원 (%5.1f%%) | ",
               c, category_names[c], category_sales[c], share);
        for (int b = 0; b < bar_len; b++) {
            printf("#");
        }
        printf("\n");

        if (category_sales[c] > category_sales[best_cat]) {
            best_cat = c;
        }
    }
    printf("--------------------------------------------------------------------\n");
    if (total_revenue > 0) {
        printf("  -> 최다 누적 매출 카테고리: [%s] (%lld원)\n",
               category_names[best_cat], category_sales[best_cat]);
    }
    printf("====================================================================\n");
}

/* ==================================================================
 * [관리자 기능 6] 저번주 당일 기준 매출액 수정 (비교 대시보드 시뮬레이션)
 * ================================================================== */
void edit_last_week_sales(void) {
    int cat;
    long long new_val;

    printf("\n[관리자 6. 저번주 당일 기준 매출액 수정]\n");
    printf("현재 카테고리별 저번주 당일 기준 매출액:\n");
    for (int c = 0; c < MAX_CATEGORY; c++) {
        printf("  [%d] %-8s : %10lld 원\n", c, category_names[c], last_week_cat_sales[c]);
    }

    printf("수정할 카테고리 번호 입력 (0~3): ");
    if (scanf("%d", &cat) != 1 || cat < 0 || cat >= MAX_CATEGORY) {
        printf("[오류] 0~3 사이의 번호를 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    printf("[%s] 새로운 저번주 당일 매출액(원) 입력: ", category_names[cat]);
    if (scanf("%lld", &new_val) != 1 || new_val < 0) {
        printf("[오류] 0 이상의 금액을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    last_week_cat_sales[cat] = new_val;
    save_data();
    printf("[수정 완료] '%s' 저번주 당일 기준액이 %lld원으로 저장되었습니다.\n",
           category_names[cat], new_val);
}

/* ==================================================================
 * [관리자 기능 7] 초기 30종 더미 데이터로 강제 초기화
 * ================================================================== */
void reset_to_dummy_data(void) {
    char confirm;
    printf("\n[관리자 7. 초기 30종 더미 데이터 리셋]\n");
    printf("현재 모든 재고/매출 변경 내역을 초기화하고 초기 30종 더미로 되돌릴까요? (Y/N): ");
    scanf(" %c", &confirm);
    clear_input_buffer();

    if (confirm == 'Y' || confirm == 'y') {
        init_sample_data();
        save_data();
        printf("[초기화 완료] 초기 30종 더미 데이터가 '%s'에 저장되었습니다.\n", DATA_FILE);
    } else {
        printf(" -> 초기화를 취소했습니다.\n");
    }
}

/* ==================================================================
 * [관리자 기능 8] 시스템 구조 및 분할 파일 정보 열람 (관리자 전용)
 * ================================================================== */
void show_system_info(void) {
    printf("\n[관리자 8. 시스템 아키텍처 및 내부 모듈 정보]\n");
    printf("====================================================================\n");
    printf("  * 프로젝트 구성 : 분할 컴파일 3파일 구조 (main.c / func.c / func.h)\n");
    printf("  * 핵심 자료구조 : Product inventory[%d] (구조체 배열)\n", MAX_ITEMS);
    printf("                  : long long category_sales[%d] (누적 매출 배열)\n", MAX_CATEGORY);
    printf("                  : long long today_cat_sales[%d] (오늘 매출 배열)\n", MAX_CATEGORY);
    printf("                  : long long last_week_cat_sales[%d] (전주 비교 배열)\n", MAX_CATEGORY);
    printf("  * 영구 저장소   : %s (파이프 '|' 구분자 자동 저장/로드)\n", DATA_FILE);
    printf("  * 권한 분리     : 일반 직원 모드(POS/조회) <-> 관리자 모드(PIN 인증)\n");
    printf("  * 현재 상태     : 등록 상품 %d / %d종 (구조체 크기: %zu bytes)\n",
           item_count, MAX_ITEMS, sizeof(Product));
    printf("====================================================================\n");
}
