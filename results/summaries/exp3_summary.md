# Experiment 3 - DP and Greedy (0/1 Knapsack)

**Objective:** Compare the optimal 0/1 Knapsack DP with the benefit/cost greedy heuristic as items and budget grow, show cases where greedy is strictly worse, and verify DP against exhaustive search on small instances.

**Environment:** Windows x64, MSVC (_MSC_VER=1950), C++ standard value 202002 (/std:c++20), optimisation /O2 (compile.bat), std::chrono::high_resolution_clock, single thread. Hardware threads reported: 16.
**CPU (from OS):** Intel64 Family 6 Model 154 Stepping 3, GenuineIntel.

**Input generation:** Four hand-built cases (the supplied example and three team-created cases, one containing a zero-cost item) plus seeded random instances (integer cost in [2,20], benefit in [5,100]) with n = 8..400 and budget B = 2.5n..3n.

**Procedure:** KnapsackDP::solve and GreedyPickup::solve on identical inputs; KnapsackDP::solveExhaustive (2^n enumeration) is run untimed for n <= 20 to verify DP optimality. 2 warm-up runs then 7 timed runs per row; timed region excludes graph/data generation, I/O and correctness checks, but includes the algorithm's own data-structure initialisation.

**Metrics:** total benefit, selected item ids, DP state count (table cells (n+1)(B+1)), runtime (mean/std), greedy comparison count, optimality gap and exhaustive-search agreement.

## Results

| Case | Items | Budget | DP_benefit | DP_selected_ids | DP_state_count(cells) | DP_mean_us | DP_std_us | Greedy_benefit | Greedy_selected_ids | Greedy_mean_us | Greedy_comparisons | Gap(DP-Greedy) | Greedy_strictly_worse | DP==Exhaustive |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Supplied(A6-30 B5-24 C5-24) | 3 | 10 | 48 | 2;3 | 33 | 0.400 | 0.053 | 30 | 1 | 0.357 | 3 | 18 | YES | PASS |
| Team1(10-60 20-100 30-120) | 3 | 50 | 220 | 2;3 | 153 | 1.014 | 0.854 | 160 | 1;2 | 0.429 | 3 | 60 | YES | PASS |
| Team2(A5-11 B4-8 C4-8) | 3 | 8 | 16 | 2;3 | 27 | 0.343 | 0.049 | 11 | 1 | 0.329 | 3 | 5 | YES | PASS |
| Team3(zero-cost item + supplied) | 4 | 10 | 53 | 1;3;4 | 44 | 0.529 | 0.045 | 35 | 1;2 | 0.414 | 3 | 18 | YES | PASS |
| Random(n=8) | 8 | 20 | 123 | 2;4 | 168 | 0.843 | 0.049 | 123 | 4;2 | 1.143 | 14 | 0 | no | PASS |
| Random(n=12) | 12 | 30 | 337 | 1;2;7;9;11 | 372 | 1.714 | 0.164 | 337 | 9;1;7;2;11 | 1.200 | 30 | 0 | no | PASS |
| Random(n=16) | 16 | 40 | 473 | 2;5;7;9;13;15;16 | 656 | 2.657 | 0.232 | 473 | 2;7;15;9;16;5;13 | 1.700 | 47 | 0 | no | PASS |
| Random(n=20) | 20 | 60 | 669 | 1;2;3;6;7;11;13;16;17;20 | 1220 | 3.843 | 0.168 | 669 | 1;11;17;6;3;13;20;2;7;16 | 2.200 | 67 | 0 | no | PASS |
| Random(n=50) | 50 | 150 | 1569 | 1;11;12;14;16;19;24;25;27;28;30;31;32;35;36;41;42;43;46;48;49;50 | 7550 | 18.914 | 2.789 | 1553 | 43;19;16;31;49;11;12;24;35;27;41;46;42;25;36;1;48;30;32;50;18;28;21 | 5.157 | 228 | 16 | YES | n/a(n>20) |
| Random(n=100) | 100 | 300 | 2586 | 3;6;7;9;10;12;13;15;18;22;25;26;27;34;37;40;41;42;43;44;45;48;51;64;70;71;73;76;81;83;87;88;90;94;98;100 | 30100 | 60.629 | 3.614 | 2586 | 43;71;27;100;3;51;81;90;73;87;42;98;15;22;26;9;94;12;40;25;88;18;83;13;70;6;7;34;41;76;64;37;45;10;67;44;52 | 10.471 | 570 | 0 | no | n/a(n>20) |
| Random(n=200) | 200 | 600 | 5456 | 7;8;12;13;17;22;25;30;32;36;43;44;47;58;59;61;62;63;65;68;70;72;74;81;84;89;90;91;92;95;100;101;104;106;108;109;110;111;114;117;120;123;125;128;135;139;141;142;143;144;148;153;156;160;162;164;165;166;167;173;174;177;179;181;182;183;188;192;193;194;195;198;200 | 120200 | 246.557 | 32.456 | 5456 | 198;141;182;95;84;123;100;192;117;108;183;148;162;181;143;43;109;142;188;30;106;125;25;61;44;101;135;179;173;128;166;81;72;89;62;32;17;90;7;160;12;59;194;111;36;91;68;114;70;74;65;22;104;120;13;156;58;177;193;47;164;195;153;63;174;167;165;144;200;8;139;92;110 | 23.129 | 1333 | 0 | no | n/a(n>20) |
| Random(n=400) | 400 | 1200 | 11831 | 3;4;5;7;8;11;13;15;16;18;20;27;32;36;39;41;42;45;47;48;50;53;56;57;58;59;61;64;67;69;79;82;83;84;85;87;90;91;93;95;100;101;102;104;107;108;109;111;113;119;121;124;125;127;128;129;132;133;139;141;142;143;144;146;148;158;160;161;163;168;169;170;171;172;174;176;179;182;186;187;191;192;205;208;213;216;218;219;224;225;226;228;235;236;238;239;242;243;248;250;252;256;257;258;260;261;262;263;266;267;269;271;273;274;275;283;284;291;296;298;299;300;303;304;306;309;310;311;314;315;316;317;319;323;325;326;329;331;333;336;344;345;348;350;352;353;354;355;356;358;361;363;368;369;370;371;373;374;375;378;379;380;383;384;386;387;390;393;394;395;396;399 | 480400 | 953.629 | 136.690 | 11827 | 148;310;187;64;317;163;5;363;50;124;299;274;387;142;179;390;329;127;395;216;132;235;56;18;27;182;242;262;358;113;91;15;39;57;218;59;172;283;344;345;252;171;374;306;379;32;141;205;100;368;271;226;394;315;352;42;111;61;260;296;370;176;102;93;239;309;16;238;87;108;129;275;186;225;325;396;133;323;36;45;257;250;336;371;8;11;85;316;384;224;356;256;107;258;219;170;378;192;267;104;69;399;158;314;228;13;319;350;353;161;168;361;236;298;53;174;373;47;243;125;101;191;213;369;109;284;4;333;380;7;208;143;248;83;300;128;303;79;144;326;266;273;95;393;58;20;291;160;263;354;383;139;169;355;41;375;121;331;304;311;90;146;67;82;162;269;386;348;48;84;261;119;357 | 54.186 | 3038 | 4 | YES | n/a(n>20) |

## Interpretation

The supplied example gives greedy 30 versus DP 48, and all three team cases are strictly suboptimal for greedy, demonstrating that ratio ordering is not optimal. On random instances greedy is sometimes optimal and sometimes slightly worse, so no guarantee follows from these samples. DP matched exhaustive search on every instance with n <= 20. Theory: DP is O(nB) time and space (pseudo-polynomial in the budget B) - the state-count column grows with n*B as predicted - while greedy is O(n log n) and typically far faster; measured runtimes are consistent with this but are not used to infer complexity. Fuel, time and nitro are not mixed: the single budget here is explicitly the integer scaled detour penalty (metres of detour), as documented in the report.

## Limitations

Random costs/benefits are not drawn from the real circuits; the real circuits only have 1-2 nitro pickups, so the game instance itself is tiny. Times of a few microseconds are near timer resolution.

## Conclusion

DP is always optimal and verified; greedy is a fast but non-optimal heuristic, strictly worse on every constructed counter-example.
