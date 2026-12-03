#include "funch_fix.h"

/* 전역 구조체 배열 및 매출 통계 배열 실제 정의 */
Product inventory[MAX_ITEMS];
int item_count = 0;
int category_sales[MAX_CATEGORY] = { 0, 0, 0, 0 };
const char* category_names[MAX_CATEGORY] = { "음료", "스낵", "생활용품", "신선식품" };

/* ==================================================================
 * [유틸리티 함수] 입력 버퍼 정리, 공백 포함 문자열 입력, 화면 대기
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
        }
        else {
            clear_input_buffer(); // 입력 길이가 버퍼를 초과한 경우 잔여 문자 제거
        }
    }
    else {
        buffer[0] = '\0';
    }

    /* 파일 구분자('|')가 입력되면 데이터 깨짐 방지를 위해 '-'로 자동 치환 */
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

/* ==================================================================
 * [데이터 휘발 방지] 동기화 / 저장 / 불러오기 / 초기화
 * ================================================================== */
void sync_category_sales(void) {
    for (int c = 0; c < MAX_CATEGORY; c++) {
        category_sales[c] = 0;
    }
    for (int i = 0; i < item_count; i++) {
        int cat = inventory[i].category;
        if (cat >= 0 && cat < MAX_CATEGORY) {
            category_sales[cat] += inventory[i].sales_count * inventory[i].sell_price;
        }
    }
}

void save_data(void) {
    FILE* fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("[오류] 데이터 파일(%s)을 저장할 수 없습니다.\n", DATA_FILE);
        return;
    }

    /* 공백이 있는 상품명도 안전하게 저장하기 가능 */
    for (int i = 0; i < item_count; i++) {
        fprintf(fp, "%d|%s|%d|%d|%d|%d|%d|%d\n",
            inventory[i].id,
            inventory[i].name,
            inventory[i].category,
            inventory[i].cost_price,
            inventory[i].sell_price,
            inventory[i].stock,
            inventory[i].safe_stock,
            inventory[i].sales_count);
    }

    fclose(fp);
}

int load_data(void) {
    FILE* fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        return 0; // 저장 파일이 없는 최초 실행 상태
    }

    char line[256];
    item_count = 0;

    while (item_count < MAX_ITEMS && fgets(line, sizeof(line), fp) != NULL) {
        Product p;
        /* %49[^|] : '|' 문자가 나오기 전까지의 모든 문자(공백 포함)를 상품명으로 읽음 */
        if (sscanf(line, "%d|%49[^|]|%d|%d|%d|%d|%d|%d",
            &p.id, p.name, &p.category,
            &p.cost_price, &p.sell_price,
            &p.stock, &p.safe_stock, &p.sales_count) == 8) {
            if (p.category >= 0 && p.category < MAX_CATEGORY) {
                inventory[item_count++] = p;
            }
        }
    }

    fclose(fp);

    if (item_count == 0) {
        return 0; // 파일이 비어 있으면 초기 샘플 데이터로 복구
    }

    sync_category_sales();

    printf("========================================================\n");
    printf(" [자동 로드 완료] '%s'에서 상품 %d종을 불러왔습니다.\n", DATA_FILE, item_count);
    printf("========================================================\n");
    return 1;
}

void init_sample_data(void) {
    Product samples[5] = {
        { 1001, "제주 삼다수 500ml", 0,  450, 1000, 25, 10, 12 },
        { 1002, "아메리카노 캔",      0,  700, 1800,  4, 10, 20 },
        { 2001, "포카칩 오리지널",    1,  900, 1700, 15,  8,  9 },
        { 3001, "물티슈 100매",       2,  800, 2000,  3,  5,  7 },
        { 4001, "친환경 우유 1L",     3, 1800, 3200, 12,  6, 15 }
    };

    item_count = 5;
    for (int i = 0; i < item_count; i++) {
        inventory[i] = samples[i];
    }
    sync_category_sales();

    printf("========================================================\n");
    printf(" [최초 실행] 초기 샘플 데이터 %d종이 생성 및 저장되었습니다.\n", item_count);
    printf("========================================================\n");
}

/* ==================================================================
 * [UI 함수] 메뉴 화면 출력
 * ================================================================== */
void print_menu(void) {
    printf("\n+--------------------------------------------------------+\n");
    printf("|       스마트 매장 재고 및 매출 관리 시스템 (POS)       |\n");
    printf("+--------------------------------------------------------+\n");
    printf("|  1. 상품 등록 및 입고                                  |\n"); // (add_item)    
    printf("|  2. 상품 판매 및 출고                                  |\n"); // (sell_item)       
	printf("|  3. 전체 재고 현황 조회                                |\n"); // (print_all)
	printf("|  4. 상품 키워드/카테고리 탐색                          |\n"); // (search_item)
	printf("|  5. 안전재고 경보/자동발주                             |\n");// (check_low_stock)
	printf("|  6. 인기순위 조회                                      |\n"); // (sort_by_sales)
	printf("|  7. 매출/순이익 시각화 리포트                          |\n"); // (show_sales_report)
	printf("|  8. 상품 정보 수정 및 삭제                             |\n"); // (manage_item)
	printf("|  9. 판매 취소 및 환불 처리                             |\n"); //   (refund_item)
	printf("|  0. 저장 후 프로그램 종료                              |\n"); // (save_data + exit)    
    printf("+--------------------------------------------------------+\n");
    printf(" 메뉴 선택 (1~9, 종료:0) >> ");
}

/* ==================================================================
   1. 상품 신규 등록 및 추가 입고
 * ================================================================== */
void add_item(void) {
    int id, index, add_qty;

    printf("\n[1. 상품 등록 및 입고]\n");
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
        printf(" -> 기존 상품 확인: [%s] (현재 재고: %d개)\n",
            inventory[index].name, inventory[index].stock);
        printf("추가 입고할 수량 입력: ");
        if (scanf("%d", &add_qty) != 1 || add_qty <= 0) {
            printf("[오류] 입고 수량은 1개 이상이어야 합니다.\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();

        inventory[index].stock += add_qty;
        save_data(); // 변경 즉시 자동 저장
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
    new_item.id = id;
    new_item.sales_count = 0;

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

    printf("안전 재고 기준 수량 입력: ");
    if (scanf("%d", &new_item.safe_stock) != 1 || new_item.safe_stock < 0) {
        printf("[오류] 올바른 안전 재고 수량을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    inventory[item_count++] = new_item;
    save_data(); // 변경 즉시 자동 저장

    printf("[등록 완료] 신규 상품 '%s'(품번: %d) 등록이 완료되었습니다. (자동 저장됨)\n",
        new_item.name, new_item.id);
}

/* ==================================================================
   2. 상품 판매 및 출고 
 * ================================================================== */
void sell_item(void) {
    int id, index, sell_qty;

    printf("\n[2. 상품 판매 및 출고 (POS)]\n");
    printf("판매할 상품 품번(ID) 입력: ");
    if (scanf("%d", &id) != 1) {
        printf("[오류] 숫자로 된 품번을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    index = find_item_index_by_id(id);
    if (index == -1) {
        printf("[오류] 해당 품번(%d)의 상품이 존재하지 않습니다.\n", id);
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

    inventory[index].stock -= sell_qty;
    inventory[index].sales_count += sell_qty;

    long long total_price = (long long)sell_qty * inventory[index].sell_price;
    sync_category_sales();
    save_data(); // 판매 직후 자동 저장

    printf("[판매 완료] '%s' %d개 출고 (결제 금액: %lld원 / 남은 재고: %d개)\n",
        inventory[index].name, sell_qty, total_price, inventory[index].stock);

    if (inventory[index].stock < inventory[index].safe_stock) {
        printf(" * [안전재고 경보] '%s' 현재고(%d개)가 안전재고(%d개) 미만입니다!\n",
            inventory[index].name, inventory[index].stock, inventory[index].safe_stock);
    }
}

/* ==================================================================
   3. 전체 재고 현황 조회
 * ================================================================== */
void print_all(void) {
    printf("\n[3. 전체 재고 현황 조회 (총 %d종)]\n", item_count);
    if (item_count == 0) {
        printf(" -> 등록된 상품이 없습니다.\n");
        return;
    }

    printf("=========================================================================================\n");
    printf("%-6s | %-20s | %-8s | %8s | %8s | %6s | %6s | %6s | %-6s\n",
        "품번", "상품명", "카테고리", "원가", "판매가", "재고", "안전", "판매", "상태");
    printf("-----------------------------------------------------------------------------------------\n");

    for (int i = 0; i < item_count; i++) {
        const char* status = (inventory[i].stock < inventory[i].safe_stock) ? "부족!" : "정상";
        printf("%-6d | %-20s | %-8s | %7d원 | %7d원 | %5d개 | %5d개 | %5d개 | %-6s\n",
            inventory[i].id,
            inventory[i].name,
            category_names[inventory[i].category],
            inventory[i].cost_price,
            inventory[i].sell_price,
            inventory[i].stock,
            inventory[i].safe_stock,
            inventory[i].sales_count,
            status);
    }
    printf("=========================================================================================\n");
}

/* ==================================================================
   4. 상품 키워드(strstr) 및 카테고리 필터 탐색
 * ================================================================== */
void search_item(void) {
    int mode = 0;
    int found_count = 0;

    printf("\n[4. 상품 탐색]\n");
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

        printf("\n---------------------------------------------------------------------------------\n");
        printf("%-6s | %-20s | %-8s | %8s | %6s | %6s\n",
            "품번", "상품명", "카테고리", "판매가", "현재고", "판매량");
        printf("---------------------------------------------------------------------------------\n");

        for (int i = 0; i < item_count; i++) {
            if (strstr(inventory[i].name, keyword) != NULL) {
                printf("%-6d | %-20s | %-8s | %7d원 | %5d개 | %5d개\n",
                    inventory[i].id, inventory[i].name,
                    category_names[inventory[i].category],
                    inventory[i].sell_price, inventory[i].stock,
                    inventory[i].sales_count);
                found_count++;
            }
        }
        printf("---------------------------------------------------------------------------------\n");
        printf(" -> 키워드 '%s' 검색 결과: 총 %d건\n", keyword, found_count);
    }
    else {
        int target_cat;
        printf("조회할 카테고리 선택 (0:음료, 1:스낵, 2:생활용품, 3:신선식품): ");
        if (scanf("%d", &target_cat) != 1 || target_cat < 0 || target_cat >= MAX_CATEGORY) {
            printf("[오류] 0~3 사이의 카테고리 번호를 입력하세요.\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();

        printf("\n[%s 카테고리 상품 목록]\n", category_names[target_cat]);
        printf("---------------------------------------------------------------------------------\n");
        printf("%-6s | %-20s | %8s | %8s | %6s | %6s\n",
            "품번", "상품명", "원가", "판매가", "현재고", "판매량");
        printf("---------------------------------------------------------------------------------\n");

        for (int i = 0; i < item_count; i++) {
            if (inventory[i].category == target_cat) {
                printf("%-6d | %-20s | %7d원 | %7d원 | %5d개 | %5d개\n",
                    inventory[i].id, inventory[i].name,
                    inventory[i].cost_price, inventory[i].sell_price,
                    inventory[i].stock, inventory[i].sales_count);
                found_count++;
            }
        }
        printf("---------------------------------------------------------------------------------\n");
        printf(" -> 총 %d종의 상품이 조회되었습니다.\n", found_count);
    }
}

/* ==================================================================
   5. 안전재고 경보 및 자동 발주 시스템
 * ================================================================== */
void check_low_stock(void) {
    int low_count = 0;
    char answer;

    printf("\n[5. 안전재고 경보 및 자동발주 시스템]\n");
    printf("-------------------------------------------------------------------------\n");
    for (int i = 0; i < item_count; i++) {
        if (inventory[i].stock < inventory[i].safe_stock) {
            int shortage = inventory[i].safe_stock - inventory[i].stock;
            printf(" [경보] 품번:%d | %-18s | 현재고:%3d개 | 안전:%3d개 (부족:%3d개)\n",
                inventory[i].id, inventory[i].name,
                inventory[i].stock, inventory[i].safe_stock, shortage);
            low_count++;
        }
    }
    printf("-------------------------------------------------------------------------\n");

    if (low_count == 0) {
        printf(" -> 현재 안전재고 미만인 상품이 없습니다. 모든 재고가 안정적입니다.\n");
        return;
    }

    printf(" -> 총 %d종의 상품이 안전재고 미만입니다.\n", low_count);
    printf(" -> 안전재고의 2배수 수량으로 일괄 자동 발주하시겠습니까? (Y/N): ");
    scanf(" %c", &answer);
    clear_input_buffer();

    if (answer == 'Y' || answer == 'y') {
        long long total_order_cost = 0;
        printf("\n[자동 발주 처리 결과]\n");
        for (int i = 0; i < item_count; i++) {
            if (inventory[i].stock < inventory[i].safe_stock) {
                int target_stock = inventory[i].safe_stock * 2;
                int order_qty = target_stock - inventory[i].stock;
                inventory[i].stock += order_qty;
                total_order_cost += (long long)order_qty * inventory[i].cost_price;

                printf(" * [%s] %d개 자동 발주 완료 -> 현재 재고: %d개\n",
                    inventory[i].name, order_qty, inventory[i].stock);
            }
        }
        save_data(); // 발주 완료 후 자동 저장
        printf(" -> 총 발주 매입 원가: %lld원 (자동 저장됨)\n", total_order_cost);
    }
    else {
        printf(" -> 자동 발주를 취소했습니다.\n");
    }
}

/* ==================================================================
   6. 인기순위 조회 (원본 배열 순서 보존)
 * ================================================================== */
void sort_by_sales(void) {
    if (item_count == 0) {
        printf("\n -> 정렬할 상품 데이터가 없습니다.\n");
        return;
    }

    Product sorted[MAX_ITEMS];
    for (int i = 0; i < item_count; i++) {
        sorted[i] = inventory[i];
    }

    /* 버블 정렬(Bubble Sort): 누적 판매량 내림차순 */
    for (int i = 0; i < item_count - 1; i++) {
        for (int j = 0; j < item_count - 1 - i; j++) {
            if (sorted[j].sales_count < sorted[j + 1].sales_count) {
                Product temp = sorted[j];
                sorted[j] = sorted[j + 1];
                sorted[j + 1] = temp;
            }
        }
    }

    printf("\n[6. 상품 인기순위 조회 (판매량 기준 내림차순 - 버블 정렬)]\n");
    printf("=============================================================================\n");
    printf("%-4s | %-6s | %-20s | %-8s | %8s | %11s\n",
        "순위", "품번", "상품명", "카테고리", "누적판매", "누적매출액");
    printf("-----------------------------------------------------------------------------\n");

    for (int i = 0; i < item_count; i++) {
        long long item_revenue = (long long)sorted[i].sales_count * sorted[i].sell_price;
        printf("%2d위 | %-6d | %-20s | %-8s | %6d개 | %10lld원\n",
            i + 1,
            sorted[i].id,
            sorted[i].name,
            category_names[sorted[i].category],
            sorted[i].sales_count,
            item_revenue);
    }
    printf("=============================================================================\n");
}

/* ==================================================================
   7. 매출/순이익 정산 및 카테고리 시각화 리포트
 * ================================================================== */
void show_sales_report(void) {
    long long total_revenue = 0;       // 총 매출액
    long long total_cost = 0;          // 총 매출원가
    long long net_profit = 0;          // 순이익
    long long stock_asset_value = 0;   // 현재 보유 재고 총 자산가치(원가 기준)
    double profit_margin = 0.0;        // 순이익률 (%)

    sync_category_sales();

    for (int i = 0; i < item_count; i++) {
        total_revenue += (long long)inventory[i].sales_count * inventory[i].sell_price;
        total_cost += (long long)inventory[i].sales_count * inventory[i].cost_price;
        stock_asset_value += (long long)inventory[i].stock * inventory[i].cost_price;
    }

    net_profit = total_revenue - total_cost;
    if (total_revenue > 0) {
        profit_margin = ((double)net_profit / (double)total_revenue) * 100.0;
    }

    printf("\n[7. 스마트 매장 매출 및 재무 정산 리포트]\n");
    printf("================================================================\n");
    printf(" [A] 전체 재무 정산 요약\n");
    printf("----------------------------------------------------------------\n");
    printf("  * 총 매출액 (Gross Sales)     : %12lld 원\n", total_revenue);
    printf("  * 총 매출원가 (COGS)          : %12lld 원\n", total_cost);
    printf("  * 순이익 (Net Profit)         : %12lld 원\n", net_profit);
    printf("  * 순이익률 (Profit Margin)    : %11.2f %%\n", profit_margin);
    printf("  * 보유 재고 자산가치(원가기준): %12lld 원\n", stock_asset_value);
    printf("================================================================\n");
    printf(" [B] 카테고리 배열(category_sales[4]) 매출 비중 시각화\n");
    printf("----------------------------------------------------------------\n");

    int best_cat = 0;
    for (int c = 0; c < MAX_CATEGORY; c++) {
        double share = (total_revenue > 0)
            ? ((double)category_sales[c] / (double)total_revenue) * 100.0
            : 0.0;

        /* 5%당 '#' 1칸으로 ASCII 막대그래프 출력 (최대 20칸) */
        int bar_len = (int)(share / 5.0 + 0.5);
        printf("  * [%d] %-8s | %9d원 (%5.1f%%) | ",
            c, category_names[c], category_sales[c], share);
        for (int b = 0; b < bar_len; b++) {
            printf("#");
        }
        printf("\n");

        if (category_sales[c] > category_sales[best_cat]) {
            best_cat = c;
        }
    }
    printf("----------------------------------------------------------------\n");
    if (total_revenue > 0) {
        printf("  -> 최다 매출 효자 카테고리: [%s] (%d원)\n",
            category_names[best_cat], category_sales[best_cat]);
    }
    printf("================================================================\n");
}

/* ==================================================================
   8.  상품 정보 수정 및 삭제 
 * ================================================================== */
void manage_item(void) {
    int id, index, action;

    printf("\n[8. 상품 정보 수정 및 삭제]\n");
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

    printf(" -> 선택 상품: [%s] | 원가:%d원 | 판매가:%d원 | 안전재고:%d개\n",
        inventory[index].name, inventory[index].cost_price,
        inventory[index].sell_price, inventory[index].safe_stock);
    printf("작업 선택 (1: 정보 수정, 2: 상품 삭제): ");
    if (scanf("%d", &action) != 1 || (action != 1 && action != 2)) {
        printf("[오류] 1 또는 2를 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    if (action == 1) {
        int field;
        printf("수정할 항목 (1: 상품명, 2: 원가/판매가, 3: 안전재고 기준): ");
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
        }
        else if (field == 2) {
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
            sync_category_sales();
        }
        else if (field == 3) {
            int new_safe;
            printf("새 안전재고 기준 수량 입력: ");
            if (scanf("%d", &new_safe) != 1 || new_safe < 0) {
                printf("[오류] 올바른 수량을 입력하세요.\n");
                clear_input_buffer();
                return;
            }
            clear_input_buffer();
            inventory[index].safe_stock = new_safe;
        }

        save_data();
        printf("[수정 완료] 상품 정보가 변경 및 자동 저장되었습니다.\n");
    }
    else {
        char confirm;
        printf("정말로 '%s'(품번:%d)을(를) 삭제하시겠습니까? (Y/N): ",
            inventory[index].name, inventory[index].id);
        scanf(" %c", &confirm);
        clear_input_buffer();

        if (confirm == 'Y' || confirm == 'y') {
            /* 배열 요소 삭제: 뒤의 요소들을 한 칸씩 앞으로 당겨 빈 공간 제거 */
            for (int i = index; i < item_count - 1; i++) {
                inventory[i] = inventory[i + 1];
            }
            item_count--;
            sync_category_sales();
            save_data();
            printf("[삭제 완료] 해당 상품이 목록에서 삭제되었습니다. (자동 저장됨)\n");
        }
        else {
            printf(" -> 삭제를 취소했습니다.\n");
        }
    }
}

/* ==================================================================
   9. 판매 취소 및 환불 처리
 * ================================================================== */
void refund_item(void) {
    int id, index, refund_qty;

    printf("\n[9. 판매 취소 및 환불 처리]\n");
    printf("환불할 상품 품번(ID) 입력: ");
    if (scanf("%d", &id) != 1) {
        printf("[오류] 숫자로 된 품번을 입력하세요.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    index = find_item_index_by_id(id);
    if (index == -1) {
        printf("[오류] 해당 품번(%d)의 상품이 없습니다.\n", id);
        return;
    }

    if (inventory[index].sales_count <= 0) {
        printf("[안내] '%s' 상품은 누적 판매 내역이 없어 환불할 수 없습니다.\n",
            inventory[index].name);
        return;
    }

    printf(" -> 선택 상품: [%s] | 누적 판매량: %d개 | 판매단가: %d원\n",
        inventory[index].name, inventory[index].sales_count, inventory[index].sell_price);
    printf("환불(판매 취소)할 수량 입력: ");
    if (scanf("%d", &refund_qty) != 1 || refund_qty <= 0 || refund_qty > inventory[index].sales_count) {
        printf("[오류] 환불 수량은 1개 이상, 누적 판매량(%d개) 이하이어야 합니다.\n",
            inventory[index].sales_count);
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    /* 재고 복구 및 누적 판매량 차감 */
    inventory[index].stock += refund_qty;
    inventory[index].sales_count -= refund_qty;
    long long refund_amount = (long long)refund_qty * inventory[index].sell_price;

    sync_category_sales();
    save_data();

    printf("[환불 완료] '%s' %d개 환불 (환불액: %lld원 / 복구 후 재고: %d개)\n",
        inventory[index].name, refund_qty, refund_amount, inventory[index].stock);
}