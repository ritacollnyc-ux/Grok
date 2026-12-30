/* Deliberately wrong: >= instead of >. */
long long candidate_ge(long long income) {
    if (income >= 100000) return income * 10;
    return 0;
}
