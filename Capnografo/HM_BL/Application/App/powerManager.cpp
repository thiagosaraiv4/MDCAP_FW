/*
 * powerManager.c
 *
 *  Created on: Jun 16, 2024
 *      Author: Samuel
 */

#include <main.h>
#include <app.h>
#include <Devices.hpp>

BQ24295_IC bq24295(&hi2c4);
BQ27441 batteryGauge(&hi2c4);

void initPowerManager()
{
	HAL_GPIO_WritePin(PRH_EN_GPIO_Port, PRH_EN_Pin, GPIO_PIN_SET);
	batteryGauge.begin();
}

/* Aqui havia `String batt;`, montada a cada segundo por
 * `batt = bq24295.getStatus()` e nunca lida: seis pedacos alocados no heap
 * da newlib por segundo, com o _sbrk da libnosys sem limite (desde 26/11 o
 * _sbrk e o de syscalls.c, que recusa e para), e uma alocacao global antes
 * do main() em todo build (AUD-CORE-APP-044, DOC-SW-06 1.3). Tirada em
 * 25/11/2026. O estado do carregador volta quando houver quem o leia, como
 * campo numerico e nao como texto. */

void BatteryStats()
{


	/* A TENSAO PRIMEIRO, e ela decide se o resto vale.
	 *
	 * Bateria descarregada de verdade ainda reporta uns 3000 mV -- abaixo
	 * disso o aparelho ja teria desligado. Zero volt nao e bateria vazia: e
	 * medidor que nao respondeu. No kit de avaliacao nao ha BQ27441 nenhum, e
	 * o hi2c4 nem chega a ser inicializado.
	 *
	 * Sem esta guarda, os sete valores abaixo iam para a barra de estado como
	 * se fossem medidas. */
	hmbl.batt.volts = batteryGauge.voltage();
	hmbl.batt.valido = (hmbl.batt.volts != 0);

	if(!hmbl.batt.valido)
	{
		hmbl.batt.soc = 0;
		hmbl.batt.current = 0;
		hmbl.batt.fullCapacity = 0;
		hmbl.batt.capacity = 0;
		hmbl.batt.power = 0;
		hmbl.batt.health = 0;
		return;
	}

	// Read battery stats from the BQ27441-G1A
	hmbl.batt.soc = batteryGauge.soc();  // Read state-of-charge (%)
	hmbl.batt.current = batteryGauge.current(AVG); // Read average current (mA)
	hmbl.batt.fullCapacity = batteryGauge.capacity(FULL); // Read full capacity (mAh)
	hmbl.batt.capacity = batteryGauge.capacity(REMAIN); // Read remaining capacity (mAh)
	hmbl.batt.power = batteryGauge.power(); // Read average power draw (mW)
	hmbl.batt.health = batteryGauge.soh(); // Read state-of-health (%)

	return;
}


//// Set BATTERY_CAPACITY to the design capacity of your battery.
//const unsigned int BATTERY_CAPACITY = 2200; // e.g. 2200mAh battery
////lowest operational voltage in mV
//const uint16_t TERMINATE_VOLTAGE = 3000;
//
////current at which charger stops charging battery in mA
////in case of Sparkfun Battery Babysitter board:
//// 100mA charge current --> 12mA
//// 500mA charge current --> 60mA
//const uint16_t TAPER_CURRENT = 60;
//
//BQ27441 batteryGauge(&hi2c4);


    //	BQ24295_IC bq24295(&hi2c4);

    //	batteryGauge.begin();
    //
    //    if (batteryGauge.itporFlag()) //write config parameters only if needed
    //    {
    //    	batteryGauge.enterConfig();                 // To configure the values below, you must be in config mode
    //    	batteryGauge.setCapacity(BATTERY_CAPACITY); // Set the battery capacity
    //        /*
    //            Design Energy should be set to be Design Capacity × 3.7 if using the bq27441-G1A or Design
    //            Capacity × 3.8 if using the bq27441-G1B
    //        */
    //    	batteryGauge.setDesignEnergy(BATTERY_CAPACITY * 3.7f);
    //
    //        /*
    //            Terminate Voltage should be set to the minimum operating voltage of your system. This is the target
    //            where the gauge typically reports 0% capacity
    //        */
    //    	batteryGauge.setTerminateVoltage(TERMINATE_VOLTAGE);
    //
    //        /*
    //            Taper Rate = Design Capacity / (0.1 * Taper Current)
    //        */
    //    	batteryGauge.setTaperRate(10 * BATTERY_CAPACITY / TAPER_CURRENT);
    //
    //    	batteryGauge.exitConfig(); // Exit config mode to save changes
    //    }

    // Set boost voltage to default (5.125V)
    //bq24295.setBoostVoltage(0b1001);

    // Set fast charge current limit to default (2048mA)
    //bq24295.setFastChargeCurrent(0b110000);

    //  String partNumber = bq24295.getPartNumber();
    //  String partFaults = bq24295.getFaults();
    //  String partStatus = bq24295.getStatus();







    //HAL_Delay(500);
    //HAL_GPIO_WritePin(PRH_EN_GPIO_Port, PRH_EN_Pin, GPIO_PIN_SET);
