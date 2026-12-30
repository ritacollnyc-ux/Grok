/* Deliberately wrong: rate 0.15 instead of 0.10. */
long long candidate_rate15(long long income) {
    if (income > 100000) return income * 15;
    return 0;
}
