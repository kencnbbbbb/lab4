#!/usr/bin/env python3
"""Независимые проверки CLI: код завершения, формула, общие данные и тайм-аут."""
import pathlib,random,re,subprocess
root=pathlib.Path(__file__).resolve().parents[1]
rng=random.Random(5225);checks=0
def call(lang,task,data,ok=True):
 global checks
 p=subprocess.run([str(root/'bin'/('lab4_'+lang)),str(task)],input=data,text=True,capture_output=True,timeout=30)
 assert (p.returncode==0)==ok,(lang,task,p.returncode,p.stdout,p.stderr)
 checks+=1;return p.stdout
for lang in ['cpp','go']:
 for seed in range(20):
  rows=[];marks=[];n=rng.randrange(0,25)
  for i in range(n):
   group=rng.choice(['АБ-521','АБ-522']);exams=[]
   for j in range(rng.randrange(0,9)):
    semester=rng.randrange(1,4);grade=rng.randrange(2,6);exams.extend([str(semester),'Предмет '+str(j),str(grade)])
    if group=='АБ-522' and semester==1:marks.append(grade)
   rows.extend(['ФИО '+str(i),group,str(len(exams)//3),*exams])
  data='\n'.join(['1',str(n),'64',*rows,'АБ-522','1','1'])+'\n'
  out=call(lang,2,data);found=re.findall(r'(?:SEQ|PAR) SUM=(\d+) COUNT=(\d+)',out)
  assert found==[(str(sum(marks)),str(len(marks)))]*2,(found,marks)
 for data in ['1\n1\n0\n','1\n1\n1\nФИО\nГ\n1\n1\nПредмет\n6\n','2\n-1\n','2\n1x\n','2\n0\n1\nАБ-522\n0\n','1\n1\n1\n\n','2\n999999999999999999999\n']:
  call(lang,2,data,False)
 call(lang,1,'0\n',False);call(lang,1,'64\n100000\n1\n',False)
 call(lang,3,'1\n',False);call(lang,3,'5\n0\n',False)
 for n in [2,3,5,8,32]:
  out=call(lang,3,f'{n}\n100\n0\n0\n');assert 'FORKS=FREE FIFO=OK CHECK=OK' in out
  assert all(f'P{i}=100' in out for i in range(n))
 out=call(lang,0,'0\n',False) # номер 0 разрешён только в интерактивном меню
 p=subprocess.run([str(root/'bin'/('lab4_'+lang))],input='1\n2\n3\n1\n3\n2\n1\n0\n0\n0\n',text=True,capture_output=True,timeout=30)
 assert p.returncode==0 and p.stdout.count('ЛР4 —')==3,(p.stdout,p.stderr);checks+=1
 # Группы и оценки генератора совпадают с независимым xorshift32.
 state=42;s=c=0
 def next32():
  global state
  state^=(state<<13)&0xffffffff;state^=state>>17;state^=(state<<5)&0xffffffff;return state
 for i in range(1001):
  group=521+next32()%3
  for semester in [1,2]:
   for j in range(4):
    grade=2+next32()%4
    if group==522 and semester==1:s+=grade;c+=1
 out=call(lang,2,'2\n1001\n7\nАБ-522\n1\n1\n')
 assert re.findall(r'(?:SEQ|PAR) SUM=(\d+) COUNT=(\d+)',out)==[(str(s),str(c))]*2
print(f'INTEGRATION CHECKS={checks} PASS; independent averages, invalid input, menu, timeout, FIFO')
