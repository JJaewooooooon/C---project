#include "func.h"

int main(void) {
    int choice = -1;

#ifdef _WIN32
    /* 윈도우 콘솔 창의 출력/입력 인코딩을 UTF-8(65001)로 고정 */
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    /* 1. 저장된 데이터 파일 불러오기 (없으면 초기 30종 더미 데이터 생성 후 저장) */
    if (!load_data()) {
        init_sample_data();
        save_data();
    }

    /* 프로그램 시작 직후 한 페이지 통합 대시보드 자동 표시 */
    show_daily_dashboard();

    /* 2. 일반 모드(직원용 POS) 메인 컨트롤러 루프 */
    while (1) {
        print_general_menu();

        if (scanf("%d", &choice) != 1) {
            printf("\n[오류] 숫자만 입력해 주세요.\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();

        /* 종료 시 최종 데이터 안전 저장 */
        if (choice == 0) {
            save_data();
            printf("\n====================================================================\n");
            printf("  모든 데이터가 '%s'에 안전하게 저장되었습니다.\n", DATA_FILE);
            printf("  스마트 매장 재고 및 매출 관리 시스템을 종료합니다.\n");
            printf("====================================================================\n");
            break;
        }

        switch (choice) {
            case 1:
                show_daily_dashboard();  // 오늘 매출 vs 저번주 당일 비교 대시보드
                break;
            case 2:
                sell_item();             // 상품 판매 및 출고 (POS)
                break;
            case 3:
                refund_item();           // 판매 취소 및 환불
                break;
            case 4:
                print_all();             // 전체 재고 현황 조회 (원가 비노출)
                break;
            case 5:
                search_item();           // 키워드 및 카테고리 탐색
                break;
            case 6:
                sort_by_sales();         // 인기순위 버블 정렬 조회
                break;
            case 9:
                /* 관리자 모드 진입 (비밀번호 0509 인증 필요) */
                if (authenticate_admin()) {
                    run_admin_mode();
                }
                continue;                // 관리자 모드 종료/실패 후 바로 메뉴로 복귀
            default:
                printf("\n[경고] 메뉴 번호(1~6, 9, 종료:0)를 정확히 입력해 주세요.\n");
                break;
        }

        pause_screen();
    }

    return 0;
}
