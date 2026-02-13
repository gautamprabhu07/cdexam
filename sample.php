<?php
$globalCount = 10;

function calculate_total($price) {
    $tax = 0.05;
    $total = $price + ($price * $tax);
    return $total;
}
?>