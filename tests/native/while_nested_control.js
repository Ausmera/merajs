let i = 0;

while (i < 3) {
    i = i + 1;

    let j = 0;

    while (j < 5) {
        j = j + 1;

        if (j == 2) {
            continue;
        }

        if (j == 4) {
            break;
        }

        console.log(i * 10 + j);
    }
}
