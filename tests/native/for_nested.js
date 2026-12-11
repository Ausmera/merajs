for (let i = 1; i < 4; i = i + 1) {
    for (let j = 1; j < 4; j = j + 1) {
        if (j == 2) {
            continue;
        }
        console.log(i * 10 + j);
    }
}
