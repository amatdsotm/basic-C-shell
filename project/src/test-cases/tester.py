#!/bin/python3

import subprocess

def run(filename):

    fp1 = open(filename+".txt", "r")
    fp2 = open(filename+"_result.txt", "r")

    s1 = subprocess.run(["./mysh"], stdin=fp1, capture_output=True, text=True).stdout
    s2 = fp2.read()
    r1 = compare(s1, s2)

    if not r1:
        try: 
            fp3 = open(filename+"_result2.txt", "r")
            s3 = fp3.read()
            fp3.close()
            return compare(s1, s3)
        except FileNotFoundError:
            return r1

    
    fp1.close()
    fp2.close()
    return r1

def compare(s1, s2):
    return s1 == s2

ls = subprocess.run(["ls"], capture_output = True, text = True)
files = ls.stdout.split()
score = 0
total = 0
for file in files:
    if "T_" in file and not "result" in file:
        r = run(file[:-4])
        total += 1
        if r:
            print(file, ": passed")
            score += 1

        else:
            print(file, ": failed")
print("Score: ", score, "/", total)
print(score*100/total, "%")

"""
failed tests: AGING2, background, RR30_2
"""