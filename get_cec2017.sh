#!/usr/bin/env bash
set -e

git clone --depth 1 --filter=blob:none --sparse \
    https://github.com/khoirulmuzakka/Minion.git

cd Minion

git sparse-checkout set cec_input_data/input_data_2017

cp -r cec_input_data ..

cd ..
rm -rf Minion

echo "Done."