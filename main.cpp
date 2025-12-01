#include <vector>
#include <future>
#include <algorithm>
#include <iostream>
#include <atomic>

using namespace std;


const int MAX_CONCURRENT_THREADS = 4;
atomic<int> active_threads(0);


void merge(int* arr, int l, int m, int r) {
    int nl = m - l + 1;
    int nr = r - m;


    vector<int> left(nl);
    vector<int> right(nr);

    for (int i = 0; i < nl; i++)
        left[i] = arr[l + i];
    for (int j = 0; j < nr; j++)
        right[j] = arr[m + 1 + j];

    int i = 0, j = 0, k = l;

    while (i < nl && j < nr) {
        if (left[i] <= right[j])
            arr[k++] = left[i++];
        else
            arr[k++] = right[j++];
    }

    while (i < nl) arr[k++] = left[i++];
    while (j < nr) arr[k++] = right[j++];
}

void mergeSort(int* arr, int l, int r) {
    if (l >= r) return;

    int m = l + (r - l) / 2;

    bool launch_left_async = (active_threads < MAX_CONCURRENT_THREADS) && (m - l > 1000);
    future<void> left_future;

    if (launch_left_async) {
        active_threads++;
        left_future = async(launch::async, [arr, l, m](atomic<int>& counter) {
            mergeSort(arr, l, m);
            counter--;
            }, ref(active_threads));
    }
    else {
        mergeSort(arr, l, m);
    }

    bool launch_right_async = (active_threads < MAX_CONCURRENT_THREADS) && (r - m > 1000);
    future<void> right_future;
    if (launch_right_async) {
        active_threads++;
        right_future = async(launch::async, [arr, m, r](atomic<int>& counter) {
            mergeSort(arr, m + 1, r);
            counter--;
            }, ref(active_threads));
    }
    else {
        mergeSort(arr, m + 1, r);
    }

    if (launch_left_async) left_future.get();
    if (launch_right_async) right_future.get();

    merge(arr, l, m, r);
}

int main() {
    
    std::vector<int> data = { 64, 34, 25, 12, 22, 11, 90, 88, 76, 50, 42 };

    int n = data.size();

    std::cout << "The original array: ";
    for (int i = 0; i < n; ++i) {
        std::cout << data[i] << " ";
    }
    std::cout << std::endl;

    
    mergeSort(data.data(), 0, n - 1);

    std::cout << "Sorted array: ";
    for (int i = 0; i < n; ++i) {
        std::cout << data[i] << " ";
    }
    std::cout << std::endl;

    return 0;
}
