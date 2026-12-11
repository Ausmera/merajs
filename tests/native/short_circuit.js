let a = 10;

if (a == 10 || 1 / 0 == 0) {
    console.log(1);
}

if (a != 10 && 1 / 0 == 0) {
    console.log(2);
} else {
    console.log(3);
}
