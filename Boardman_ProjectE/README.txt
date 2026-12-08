1) What you did:
	I completed steps 1-7
2) How to Verify it:
	Step 1: Look at my handleTimerInterrupt function, there should still be the Tic there to confirm I did this step.
    Step 2: Look at the very top of my kernel you should see the arrays there and also my initializing them in main.
    Step 3: Look at my executeProgram function, it should be updated.
    Step 4: Look at my handleTimerInterrupt function, it should be correct.
    Step 5: exec tstpr2 in my shell, it will not hang the shell up.
    Step 6: exec number in my shell, (note that it may print out very slowly for some reason), then type (kill 1), as slow as it is, it will stop printing.
    Step 7: Quite tricky, but exec number in my shell, then exec letter. While letter is printing out, number will most likely only print out once or twice, once number prints out during letter printing out, type kill 2 to make letter stop. Number should keep printing out slowly no matter what.
