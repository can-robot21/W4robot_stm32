#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
W4Robot STM32 펌웨어 업데이트 테스트 스크립트
업데이트된 펌웨어의 기본 통신 및 모터 제어 기능을 테스트합니다.
"""

import serial
import time
import sys
import threading
from datetime import datetime

class FirmwareTester:
    def __init__(self, port, baudrate=115200):
        self.port = port
        self.baudrate = baudrate
        self.serial_conn = None
        self.connected = False
        self.test_results = {}
        
        # 테스트 명령어 정의 (업데이트된 펌웨어에 맞게)
        self.test_commands = {
            'basic': ['P', 'S', 'H'],  # 기본 명령
            'motor': ['F', 'B', 'L', 'R', 'X', 'M'],  # 모터 제어
            'system': ['REBOOT'],  # 시스템 명령
            'extended': ['PING', 'STATUS', 'HELP', 'FORWARD', 'BACKWARD', 'LEFT', 'RIGHT', 'STOP', 'MOTOR_TEST']
        }
        
    def connect(self):
        """시리얼 포트 연결"""
        try:
            self.serial_conn = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                timeout=1,
                write_timeout=1
            )
            self.connected = True
            print(f"✅ 연결 성공: {self.port} @ {self.baudrate} baud")
            return True
        except Exception as e:
            print(f"❌ 연결 실패: {e}")
            return False
    
    def disconnect(self):
        """시리얼 포트 연결 해제"""
        if self.serial_conn and self.serial_conn.is_open:
            self.serial_conn.close()
        self.connected = False
        print("🔌 연결 해제됨")
    
    def send_command(self, command):
        """명령 전송"""
        if not self.connected:
            return None
            
        try:
            # 명령 전송
            self.serial_conn.write(f"{command}\r\n".encode('utf-8'))
            self.serial_conn.flush()
            
            # 응답 수신 (타임아웃 2초)
            start_time = time.time()
            response = ""
            
            while time.time() - start_time < 2.0:
                if self.serial_conn.in_waiting > 0:
                    data = self.serial_conn.read(self.serial_conn.in_waiting)
                    response += data.decode('utf-8', errors='ignore')
                    
                    # 응답 완료 확인 (개행 문자 포함)
                    if '\n' in response:
                        break
                time.sleep(0.01)
            
            return response.strip() if response else None
            
        except Exception as e:
            print(f"❌ 명령 전송 실패: {e}")
            return None
    
    def test_basic_commands(self):
        """기본 명령 테스트"""
        print("\n🔍 기본 명령 테스트 시작...")
        
        for cmd in self.test_commands['basic']:
            print(f"테스트: '{cmd}'", end=" ... ")
            response = self.send_command(cmd)
            
            if response:
                print(f"✅ 응답: {response[:50]}...")
                self.test_results[f"basic_{cmd}"] = True
            else:
                print("❌ 응답 없음")
                self.test_results[f"basic_{cmd}"] = False
            
            time.sleep(0.5)
    
    def test_motor_commands(self):
        """모터 제어 명령 테스트"""
        print("\n🔍 모터 제어 테스트 시작...")
        
        for cmd in self.test_commands['motor']:
            print(f"테스트: '{cmd}'", end=" ... ")
            response = self.send_command(cmd)
            
            if response:
                print(f"✅ 응답: {response[:50]}...")
                self.test_results[f"motor_{cmd}"] = True
            else:
                print("❌ 응답 없음")
                self.test_results[f"motor_{cmd}"] = False
            
            time.sleep(1)  # 모터 제어 후 안전 대기
    
    def test_system_commands(self):
        """시스템 명령 테스트 (REBOOT 제외)"""
        print("\n🔍 시스템 명령 테스트 시작...")
        
        # REBOOT 명령은 별도 테스트로 분리
        for cmd in self.test_commands['system']:
            if cmd == 'REBOOT':
                print(f"테스트: '{cmd}' - 스킵됨 (별도 테스트 필요)")
                continue
                
            print(f"테스트: '{cmd}'", end=" ... ")
            response = self.send_command(cmd)
            
            if response:
                print(f"✅ 응답: {response[:50]}...")
                self.test_results[f"system_{cmd}"] = True
            else:
                print("❌ 응답 없음")
                self.test_results[f"system_{cmd}"] = False
            
            time.sleep(0.5)
    
    def test_extended_commands(self):
        """확장 명령 테스트"""
        print("\n🔍 확장 명령 테스트 시작...")
        
        for cmd in self.test_commands['extended']:
            print(f"테스트: '{cmd}'", end=" ... ")
            response = self.send_command(cmd)
            
            if response:
                print(f"✅ 응답: {response[:50]}...")
                self.test_results[f"extended_{cmd}"] = True
            else:
                print("❌ 응답 없음")
                self.test_results[f"extended_{cmd}"] = False
            
            time.sleep(0.5)
    
    def test_reboot_command(self):
        """리부트 명령 테스트 (주의: 실제로 리부트됨)"""
        print("\n🔍 리부트 명령 테스트 시작...")
        print("⚠️  주의: 이 테스트는 실제로 시스템을 리부트합니다!")
        
        response = input("리부트 테스트를 진행하시겠습니까? (y/N): ")
        if response.lower() != 'y':
            print("리부트 테스트를 건너뜁니다.")
            return
        
        print("리부트 명령 전송 중...")
        response = self.send_command('REBOOT')
        
        if response and 'REBOOT' in response:
            print("✅ 리부트 명령 응답 수신")
            print("⏳ 시스템 리부트 대기 중... (10초)")
            time.sleep(10)
            
            # 리부트 후 재연결 시도
            print("🔄 리부트 후 재연결 시도...")
            self.disconnect()
            time.sleep(2)
            
            if self.connect():
                print("✅ 리부트 후 재연결 성공")
                self.test_results['reboot_test'] = True
            else:
                print("❌ 리부트 후 재연결 실패")
                self.test_results['reboot_test'] = False
        else:
            print("❌ 리부트 명령 응답 없음")
            self.test_results['reboot_test'] = False
    
    def test_connection_stability(self):
        """연결 안정성 테스트"""
        print("\n🔍 연결 안정성 테스트 시작...")
        
        success_count = 0
        total_tests = 10
        
        for i in range(total_tests):
            print(f"연결 테스트 {i+1}/{total_tests}", end=" ... ")
            response = self.send_command('P')
            
            if response and 'PONG' in response:
                print("✅ 성공")
                success_count += 1
            else:
                print("❌ 실패")
            
            time.sleep(0.5)
        
        stability_rate = (success_count / total_tests) * 100
        print(f"연결 안정성: {stability_rate:.1f}% ({success_count}/{total_tests})")
        self.test_results['connection_stability'] = stability_rate
    
    def test_response_time(self):
        """응답 시간 테스트"""
        print("\n🔍 응답 시간 테스트 시작...")
        
        response_times = []
        
        for i in range(5):
            start_time = time.time()
            response = self.send_command('P')
            end_time = time.time()
            
            if response:
                response_time = (end_time - start_time) * 1000  # ms
                response_times.append(response_time)
                print(f"테스트 {i+1}: {response_time:.1f}ms")
            else:
                print(f"테스트 {i+1}: 응답 없음")
            
            time.sleep(0.5)
        
        if response_times:
            avg_time = sum(response_times) / len(response_times)
            print(f"평균 응답 시간: {avg_time:.1f}ms")
            self.test_results['avg_response_time'] = avg_time
        else:
            print("응답 시간 측정 실패")
            self.test_results['avg_response_time'] = None
    
    def run_all_tests(self):
        """모든 테스트 실행"""
        print("🚀 W4Robot STM32 펌웨어 업데이트 테스트 시작")
        print("=" * 60)
        
        if not self.connect():
            return False
        
        # 초기화 대기
        print("⏳ 펌웨어 초기화 대기 중...")
        time.sleep(3)
        
        # 테스트 실행
        self.test_basic_commands()
        self.test_motor_commands()
        self.test_system_commands()
        self.test_extended_commands()
        self.test_connection_stability()
        self.test_response_time()
        
        # 리부트 테스트 (선택사항)
        self.test_reboot_command()
        
        # 결과 출력
        self.print_test_results()
        
        self.disconnect()
        return True
    
    def print_test_results(self):
        """테스트 결과 출력"""
        print("\n" + "=" * 60)
        print("📊 테스트 결과 요약")
        print("=" * 60)
        
        # 기본 명령 결과
        basic_success = sum(1 for k, v in self.test_results.items() if k.startswith('basic_') and v)
        basic_total = len([k for k in self.test_results.keys() if k.startswith('basic_')])
        print(f"기본 명령: {basic_success}/{basic_total} 성공")
        
        # 모터 명령 결과
        motor_success = sum(1 for k, v in self.test_results.items() if k.startswith('motor_') and v)
        motor_total = len([k for k in self.test_results.keys() if k.startswith('motor_')])
        print(f"모터 제어: {motor_success}/{motor_total} 성공")
        
        # 시스템 명령 결과
        system_success = sum(1 for k, v in self.test_results.items() if k.startswith('system_') and v)
        system_total = len([k for k in self.test_results.keys() if k.startswith('system_')])
        print(f"시스템 명령: {system_success}/{system_total} 성공")
        
        # 확장 명령 결과
        extended_success = sum(1 for k, v in self.test_results.items() if k.startswith('extended_') and v)
        extended_total = len([k for k in self.test_results.keys() if k.startswith('extended_')])
        print(f"확장 명령: {extended_success}/{extended_total} 성공")
        
        # 연결 안정성
        if 'connection_stability' in self.test_results:
            print(f"연결 안정성: {self.test_results['connection_stability']:.1f}%")
        
        # 응답 시간
        if 'avg_response_time' in self.test_results and self.test_results['avg_response_time']:
            print(f"평균 응답 시간: {self.test_results['avg_response_time']:.1f}ms")
        
        # 전체 성공률
        total_success = basic_success + motor_success + system_success + extended_success
        total_tests = basic_total + motor_total + system_total + extended_total
        success_rate = (total_success / total_tests) * 100 if total_tests > 0 else 0
        
        print(f"\n🎯 전체 성공률: {success_rate:.1f}% ({total_success}/{total_tests})")
        
        if success_rate >= 80:
            print("🎉 펌웨어 업데이트 성공! 통신이 정상적으로 복구되었습니다.")
        elif success_rate >= 50:
            print("⚠️  부분적 성공. 일부 기능이 작동하지 않을 수 있습니다.")
        else:
            print("❌ 펌웨어 업데이트 실패. 추가 디버깅이 필요합니다.")

def main():
    if len(sys.argv) != 2:
        print("사용법: python test_firmware_update.py <COM포트>")
        print("예시: python test_firmware_update.py COM7")
        sys.exit(1)
    
    port = sys.argv[1]
    tester = FirmwareTester(port)
    
    try:
        tester.run_all_tests()
    except KeyboardInterrupt:
        print("\n\n⏹️  테스트가 중단되었습니다.")
        tester.disconnect()
    except Exception as e:
        print(f"\n❌ 테스트 중 오류 발생: {e}")
        tester.disconnect()

if __name__ == "__main__":
    main()
