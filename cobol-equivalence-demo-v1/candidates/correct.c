/* Correct candidate, also compiled into the harness as candidate_correct. */
long long candidate_correct(long long income) {
    if (income > 100000) return income * 10;
    return 0;
}
