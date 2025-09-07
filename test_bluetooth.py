#!/usr/bin/env python3
"""
Bluetooth 명령어 테스트 스크립트
STM32F103RCT6 4WD 로봇 제어용
"""

import serial
import time
import sys

class BluetoothController:
    def __init__(self, port='COM3', baudrate=115200):
        """Bluetooth 컨트롤러 초기화"""
        try:
            self.ser = serial.Serial(port, baudrate, timeout=1)
            print(f"Bluetooth 연결 성공: {port}")
        except serial.SerialException as e:
            print(f"Bluetooth 연결 실패: {e}")
            print("사용 가능한 포트:")
            self.list_ports()
            sys.exit(1)
    
    def list_ports(self):
        """사용 가능한 시리얼 포트 목록 출력"""
        import serial.tools.list_ports
        ports = serial.tools.list_ports.comports()
        for port in ports:
            print(f"  {port.device}: {port.description}")
    
    def send_command(self, command):
        """명령어 전송"""
        try:
            self.ser.write(command.encode())
            print(f"명령어 전송: {command}")
            time.sleep(0.1)
        except Exception as e:
            print(f"명령어 전송 실패: {e}")
    
    def close(self):
        """연결 종료"""
        if hasattr(self, 'ser'):
            self.ser.close()
            print("Bluetooth 연결 종료")

def main():
    """메인 함수"""
    print("=== STM32F103RCT6 4WD 로봇 Bluetooth 제어 ===")
    print("사용법: python test_bluetooth.py [COM포트]")
    print()
    
    # 포트 설정
    port = 'COM3'  # 기본값
    if len(sys.argv) > 1:
        port = sys.argv[1]
    
    # Bluetooth 컨트롤러 생성
    bt = BluetoothController(port)
    
    try:
        print("\n사용 가능한 명령어:")
        print("  F - 전진 (Forward)")
        print("  B - 후진 (Backward)")
        print("  L - 좌회전 (Left)")
        print("  R - 우회전 (Right)")
        print("  S - 정지 (Stop)")
        print("  Q - 종료 (Quit)")
        print()
        
        while True:
            command = input("명령어 입력 (F/B/L/R/S/Q): ").upper()
            
            if command == 'Q':
                break
            elif command in ['F', 'B', 'L', 'R', 'S']:
                bt.send_command(command)
            else:
                print("잘못된 명령어입니다.")
    
    except KeyboardInterrupt:
        print("\n프로그램 종료")
    finally:
        bt.close()

if __name__ == "__main__":
    main()
