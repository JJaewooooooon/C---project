#ifndef FUNC_H
#define FUNC_H

#define _CRT_SECURE_NO_WARNINGS
/* 어떤 프로젝트 설정에서도 실행 파일의 한글을 UTF-8로 강제 생성 */
#pragma execution_character_set("utf-8")

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/* 시스템 환경 상수 정의 */
#define MAX_ITEMS 100              // 최대 저장 상품 수
#define MAX_CATEGORY 4             // 카테고리 개수
#define NAME_LEN 50                // 상품명 최대 길이
#define DATA_FILE "store_data.txt" // 데이터 영구 저장 파일명

/* 상품 정보를 담는 Product 구조체 정의 */
typedef struct {
    int id;                 // 품번 (고유 번호)
    char name[NAME_LEN];    // 상품명 (공백 입력 가능하게 변경)
    int category;           // 카테고리 (0:음료, 1:스낵, 2:생활용품, 3:신선식품)
    int cost_price;         // 입고 원가
    int sell_price;         // 판매 단가
    int stock;              // 현재 재고 수량
    int safe_stock;         // 안전 재고 기준
    int sales_count;        // 누적 판매 수량
} Product;

/* 파일 간 공유되는 전역 배열 및 변수 (실제 정의는 func.c) */
extern Product inventory[MAX_ITEMS];
extern int item_count;
extern int category_sales[MAX_CATEGORY];
extern const char* category_names[MAX_CATEGORY];

/* ==================== 초기화 / 저장 / 유틸리티 함수 ==================== */
void init_sample_data(void);                // 최초 실행 시 샘플 데이터 세팅
int  load_data(void);                       // 파일에서 저장된 재고/매출 데이터 불러오기
void save_data(void);                       // 현재 재고/매출 데이터를 파일에 자동 저장
void sync_category_sales(void);             // 카테고리 매출 배열 무결성 동기화

void print_menu(void);                      // 사용자 메뉴 UI 출력
void clear_input_buffer(void);              // 입력 버퍼 비우기
void read_line(char* buffer, int size);     // 공백 포함 문자열 안전 입력
void pause_screen(void);                    // 결과 확인 후 Enter 대기
int  find_item_index_by_id(int id);         // 품번으로 배열 인덱스 탐색

/* ==================== 핵심 비즈니스 로직 함수 (1~9) ==================== */
void add_item(void);                        // 1. 상품 신규 등록 및 추가 입고
void sell_item(void);                       // 2. 상품 판매 및 출고 (POS)
void print_all(void);                       // 3. 전체 재고 현황 조회
void search_item(void);                     // 4. 상품 키워드 및 카테고리 탐색
void check_low_stock(void);                 // 5. 안전재고 경보 및 자동 발주
void sort_by_sales(void);                   // 6. 인기순위 버블 정렬 조회
void show_sales_report(void);               // 7. 매출/순이익 정산 및 시각화 리포트
void manage_item(void);                     // 8. 상품 정보 수정 및 삭제 (CRUD 완성)
void refund_item(void);                     // 9. 판매 취소 및 환불 처리

#endif /* FUNC_H */#pragma once
