
#include "misratypes.h"
#include "nvic.h"
#include "simple_R7FA0E107.h"
#include "delay.h"

void led_port_ini();
void IWDT_Refresh(void);

//
// IWDTアンダフロー時の処理 (IRQ 0)
//
void IWDT_NMIUNDF_IRQHandler(void) {

	while(1){
		R_PORT0->PODR_b.PODR13 = 1;       // P013 = High アラームLED点灯
		delay_ms(100);  // 100ms待ち
		R_PORT0->PODR_b.PODR13 = 0;       // P013 = High アラームLED消灯
		delay_ms(100);  // 100ms待ち
	}
}

//
//  IWDTの確認テスト
//  E2-Liteエミュレータで書き込み後、エミュレータとのケーブルをはずして、テスト。
//  ケーブルを接続した状態では、確認できない。
//

int main(void) {
  led_port_ini(); // LED 出力ポート設定

  NVIC_IPR[IWDT_NMIUNDF_IRQ] = 16; // ウォッチドッグタイマインターバル割り込み優先度  (0～128:0=最高,128=最低)
  NVIC_ICPR0 = 1UL << IWDT_NMIUNDF_IRQ;	// 保留中の割り込みをクリア
  NVIC_ISER0 = 1UL << IWDT_NMIUNDF_IRQ; // ウォッチドッグタイマインターバル割り込みを許可

  R_ICU->NMIER_b.IWDTEN = 0; // NMI割り込みを使用しない

  __asm volatile("cpsie i");	// マスカラブル割り込み許可

  while (1) {

	R_PORT0->PODR_b.PODR10 = 1;       // P010 = Auto/Manual LED点灯
    delay_ms(100);  // 100ms待ち

    R_PORT0->PODR_b.PODR10 = 0;       // P010 = Auto/Manual LED消灯

    delay_ms(160);  // 160ms待ち　IWDTアンダフロー発生
   // delay_ms(100);  // 100ms待ち　IWDTアンダフローしない

    IWDT_Refresh(); // IWDTリフレッシュ要求
  }
}

//
// 独立ウオッチドックタイマのリフレッシュ
//
void IWDT_Refresh(void) {
  R_IWDT->IWDTRR = 0x00; // IWDTリフレッシュ要求

  R_IWDT->IWDTRR = 0xFF; // IWDTリフレッシュ要求
}

//
// LED出力ポートの初期化
//
void led_port_ini() {
  R_PMISC->PWPR_b.B0WI = 0;  // PFSWEビットへの書き込み許可
  R_PMISC->PWPR_b.PFSWE = 1; // PmnPFSレジスタへの書き込み許可

  // P013: Alarm LED 出力
  R_PFS->PORT[0].PIN[13].PmnPFS_b.PODR = 0; // 出力データ: Low
  R_PFS->PORT[0].PIN[13].PmnPFS_b.PDR = 1;  // 方向: 出力
  R_PFS->PORT[0].PIN[13].PmnPFS_b.PSEL = 0; //

	// P010: Auto/Manual LED: Auto=点灯、Manual=消灯
  R_PFS->PORT[0].PIN[10].PmnPFS_b.PODR = 0; // 出力データ: Low
  R_PFS->PORT[0].PIN[10].PmnPFS_b.PDR = 1;  // 方向: 出力
  R_PFS->PORT[0].PIN[10].PmnPFS_b.PSEL = 0; //


  R_PMISC->PWPR_b.PFSWE = 0; // PmnPFSレジスタへの書き込み禁止
  R_PMISC->PWPR_b.B0WI = 1;  // PFSWEビットへの書き込み禁止
}
