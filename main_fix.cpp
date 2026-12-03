#include "funch_fix.h"

int main(void) {
    int choice = -1;

    /* 윈도우 콘솔 창의 출력/입력 인코딩을 UTF-8(65001)로 고정 */
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    /* 1. 저장된 데이터 파일 불러오기 (없으면 초기 샘플 데이터 세팅 후 자동 저장) */
    if (!load_data()) {
        init_sample_data();
        save_data();
    }

    /* 2. 메인 컨트롤러 루프  */
    while (1) {
        print_menu();

        if (scanf("%d", &choice) != 1) {
            printf("\n[오류] 숫자만 입력해 주세요.\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();

        /* 종료 시 최종 데이터 안전 저장 후 종료 */
        if (choice == 0) {
            save_data();
            printf("\n========================================================\n");
            printf("  모든 데이터가 '%s'에 안전하게 저장되었습니다.\n", DATA_FILE);
            printf("  스마트 매장 재고 및 매출 관리 시스템을 종료합니다.\n");
            printf("========================================================\n");
            break;
        }

        switch (choice) {
        case 1:
            add_item();
            break;
        case 2:
            sell_item();
            break;
        case 3:
            print_all();
            break;
        case 4:
            search_item();
            break;
        case 5:
            check_low_stock();
            break;
        case 6:
            sort_by_sales();
            break;
        case 7:
            show_sales_report();
            break;
        case 8:
            manage_item();
            break;
        case 9:
            refund_item();
            break;
        default:
            printf("\n[경고] 0부터 9 사이의 메뉴 번호를 선택하세요.\n");
            break;
        }

        /* 사용자가 결과 화면을 충분히 확인한 뒤 메뉴로 복귀 */
        pause_screen();
    }

    return 0;
}