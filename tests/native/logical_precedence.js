let a = 10;
let b = 20;
let c = 30;

if (a < b || b > c && c == 30) {
    console.log(1);
}

if ((a > b || b < c) && !(a == 0)) {
    console.log(2);
}

if (a > b || b > c) {
    console.log(3);
} else if (a < b && c > b) {
    console.log(4);
} else {
    console.log(5);
}
