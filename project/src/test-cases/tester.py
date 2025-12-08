#!/usr/bin/python3
import subprocess
#get files in cwd
test_n = 5
tests = []
answers = []

for i in range(1, test_n + 1):
    tests.append("tc" + str(i) + ".txt")
    answers.append("tc" + str(i) + "_result.txt")

for i in range(len(tests)):
    with open(tests[i], "r") as f:
        result = subprocess.run(["./prog"], stdin=f, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    s1 = result.stdout
    with open(answers[i], "r") as f:
        s2 = f.read()
    if (s1 == s2):
        print("Test ", i, ": passed")
    else:
        print("Test ", i, ": failed")
