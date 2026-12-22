$env:Path = "C:\msys64\ucrt64\bin;" + $env:Path
gcc main.c ui.c menu.c game.c settings.c common.c puzzles.c endings.c exit.c -o game.exe -lraylib -lopengl32 -lgdi32 -lwinmm
.\game.exe