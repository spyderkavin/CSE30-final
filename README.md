Code runs when you do a make run, but not run button idk why




WHEN MAKING CHANGES USE A NEW BRANCH TO MAKE CHANGES AND MERGE TO MAIN BRANCH AFTER CANGES WORK FOR WVWEYO

git checkout -b "new brancH name"

git add .
git commit -m "message here"
git push
IF GIT pUSH DOESNT WORK USE git push origin main


merge to main in the github repo website https://github.com/spyderkavin/CSE30-final


Instructions for adding steam plug


Open Terminal on final-project-ex-1 type in
ssh-keygen -t ed25519 -C "your_email@ucmerced.edu"

click enter for file saving dont tye anything
click enter without typing a passphrase twice

cat /home/me/.ssh/id_ed25519.pub

Copy SSH key and go to Github settings and add new SSH key yuh It shud look sm like this -> "ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAINecrxlACPMhAuhIpfLJYh6n7vu6VXI1ARDquIGGj58c kavincoolsout@gmail.com" but tats mine and it wont work for u so make ur own with the command above


then this:-

git remote add origin git@github.com:spyderkavin/CSE30-final.git

git add .
git commit -m "enter a message here type"
git push -u origin main

it might ask you are u sure and shi just say yes

if it doesnt work lmk
